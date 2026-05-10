#include "pipe_channel.h"

namespace ProximaIpc
{
    // -----------------------------------------------------------------------
    // Helpers
    // -----------------------------------------------------------------------

    // Write a length-prefixed frame to a synchronous pipe handle.
    static bool WriteFrame(HANDLE pipe, const std::vector<uint8_t>& payload)
    {
        if (payload.size() > kMaxMessageBytes)
        {
            return false;
        }
        const uint32_t len = static_cast<uint32_t>(payload.size());
        DWORD written = 0;

        if (!WriteFile(pipe, &len, sizeof(len), &written, nullptr) || written != sizeof(len))
        {
            return false;
        }
        if (!payload.empty())
        {
            if (!WriteFile(pipe, payload.data(), len, &written, nullptr) || written != len)
            {
                return false;
            }
        }
        return true;
    }

    // Read a length-prefixed frame from a synchronous pipe handle.
    static bool ReadFrame(HANDLE pipe, std::vector<uint8_t>& out)
    {
        uint32_t len = 0;
        DWORD bytesRead = 0;
        if (!ReadFile(pipe, &len, sizeof(len), &bytesRead, nullptr) || bytesRead != sizeof(len))
        {
            return false;
        }
        if (len > kMaxMessageBytes)
        {
            return false;
        }
        out.resize(len);
        if (len > 0)
        {
            if (!ReadFile(pipe, out.data(), len, &bytesRead, nullptr) || bytesRead != len)
            {
                return false;
            }
        }
        return true;
    }

    // Serialize a request into MessagePack bytes.
    static std::vector<uint8_t> SerializeRequest(
        uint64_t id, std::string_view type, const std::vector<uint8_t>& data)
    {
        msgpack::sbuffer buf;
        msgpack::packer<msgpack::sbuffer> pk(buf);
        pk.pack_map(3);
        pk.pack(std::string("id"));    pk.pack(id);
        pk.pack(std::string("type")); pk.pack(std::string(type));
        pk.pack(std::string("data")); pk.pack_bin(static_cast<uint32_t>(data.size()));
        if (!data.empty()) pk.pack_bin_body(reinterpret_cast<const char*>(data.data()),
                                             static_cast<uint32_t>(data.size()));
        return { reinterpret_cast<const uint8_t*>(buf.data()),
                 reinterpret_cast<const uint8_t*>(buf.data()) + buf.size() };
    }

    // Serialize a response into MessagePack bytes.
    static std::vector<uint8_t> SerializeResponse(
        uint64_t id, bool ok, const std::vector<uint8_t>& data, std::string_view error)
    {
        msgpack::sbuffer buf;
        msgpack::packer<msgpack::sbuffer> pk(buf);
        pk.pack_map(ok ? 3u : 3u);
        pk.pack(std::string("id"));    pk.pack(id);
        pk.pack(std::string("ok"));   pk.pack(ok);
        if (ok)
        {
            pk.pack(std::string("data")); pk.pack_bin(static_cast<uint32_t>(data.size()));
            if (!data.empty()) pk.pack_bin_body(
                reinterpret_cast<const char*>(data.data()),
                static_cast<uint32_t>(data.size()));
        }
        else
        {
            pk.pack(std::string("error")); pk.pack(std::string(error));
        }
        return { reinterpret_cast<const uint8_t*>(buf.data()),
                 reinterpret_cast<const uint8_t*>(buf.data()) + buf.size() };
    }

    // -----------------------------------------------------------------------
    // PipeServer implementation
    // -----------------------------------------------------------------------

    void PipeServer::SetResponseHandler(ResponseHandler handler)
    {
        m_responseHandler = std::move(handler);
    }

    void PipeServer::Start(std::wstring_view pipeName)
    {
        // Create a byte-mode, blocking, duplex Named Pipe.
        HANDLE h = CreateNamedPipeW(
            std::wstring(pipeName).c_str(),
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
            1,          // max instances
            65536,      // out buffer hint
            65536,      // in buffer hint
            0,          // default timeout
            nullptr);

        if (h == INVALID_HANDLE_VALUE)
        {
            winrt::throw_last_error();
        }
        m_pipe.reset(h);

        // Start the read thread; it will call ConnectNamedPipe first to wait
        // for the worker to connect.
        m_readThread = std::thread([this] { ReadLoop(); });
    }

    void PipeServer::Send(uint64_t id, std::string_view type, std::vector<uint8_t> data)
    {
        if (!IsConnected())
        {
            winrt::throw_hresult(E_NOT_VALID_STATE);
        }

        auto payload = SerializeRequest(id, type, data);
        std::lock_guard lock(m_writeMutex);
        if (!WriteFrame(m_pipe.get(), payload))
        {
            winrt::throw_last_error();
        }
    }

    void PipeServer::Stop()
    {
        m_stop.store(true, std::memory_order_release);
        if (m_pipe)
        {
            // Cancel any blocking ReadFile/ConnectNamedPipe on the pipe handle.
            CancelIoEx(m_pipe.get(), nullptr);
        }
        if (m_readThread.joinable())
        {
            m_readThread.join();
        }
        m_connected.store(false, std::memory_order_release);
    }

    void PipeServer::ReadLoop()
    {
        // Wait for the worker process to connect.
        if (!ConnectNamedPipe(m_pipe.get(), nullptr))
        {
            const DWORD err = GetLastError();
            if (err != ERROR_PIPE_CONNECTED)
            {
                return; // Cancelled or error.
            }
        }

        m_connected.store(true, std::memory_order_release);

        // Read responses until the pipe breaks or Stop() is called.
        while (!m_stop.load(std::memory_order_acquire))
        {
            std::vector<uint8_t> frame;
            if (!ReadFrame(m_pipe.get(), frame))
            {
                break;
            }

            if (!m_responseHandler)
            {
                continue;
            }

            try
            {
                // Deserialize response map.
                msgpack::object_handle oh = msgpack::unpack(
                    reinterpret_cast<const char*>(frame.data()), frame.size());
                const auto& obj = oh.get();

                if (obj.type != msgpack::type::MAP)
                {
                    continue;
                }

                Response resp{};
                for (uint32_t i = 0; i < obj.via.map.size; ++i)
                {
                    const auto& kv = obj.via.map.ptr[i];
                    std::string key = kv.key.as<std::string>();
                    if (key == "id")   resp.id    = kv.val.as<uint64_t>();
                    else if (key == "ok")    resp.ok    = kv.val.as<bool>();
                    else if (key == "data")
                    {
                        if (kv.val.type == msgpack::type::BIN)
                        {
                            const auto& bin = kv.val.via.bin;
                            resp.data.assign(
                                reinterpret_cast<const uint8_t*>(bin.ptr),
                                reinterpret_cast<const uint8_t*>(bin.ptr) + bin.size);
                        }
                    }
                    else if (key == "error") resp.error = kv.val.as<std::string>();
                }
                m_responseHandler(std::move(resp));
            }
            catch (...) { /* Malformed frame — skip. */ }
        }

        m_connected.store(false, std::memory_order_release);
    }

    // -----------------------------------------------------------------------
    // PipeClient implementation
    // -----------------------------------------------------------------------

    void PipeClient::SetRequestHandler(RequestHandler handler)
    {
        m_requestHandler = std::move(handler);
    }

    void PipeClient::Connect(std::wstring_view pipeName)
    {
        const std::wstring name(pipeName);
        constexpr int kMaxAttempts = 10;
        for (int attempt = 0; attempt < kMaxAttempts; ++attempt)
        {
            HANDLE h = CreateFileW(
                name.c_str(),
                GENERIC_READ | GENERIC_WRITE,
                0, nullptr,
                OPEN_EXISTING, 0, nullptr);

            if (h != INVALID_HANDLE_VALUE)
            {
                m_pipe.reset(h);
                return;
            }

            const DWORD err = GetLastError();
            if (err != ERROR_PIPE_BUSY)
            {
                winrt::throw_last_error();
            }

            WaitNamedPipeW(name.c_str(), 500);
        }
        winrt::throw_hresult(HRESULT_FROM_WIN32(ERROR_PIPE_BUSY));
    }

    void PipeClient::Run()
    {
        while (!m_stop.load(std::memory_order_acquire))
        {
            std::vector<uint8_t> frame;
            if (!ReadFrame(m_pipe.get(), frame))
            {
                break; // Pipe broken or Stop() cancelled.
            }

            if (!m_requestHandler)
            {
                continue;
            }

            try
            {
                msgpack::object_handle oh = msgpack::unpack(
                    reinterpret_cast<const char*>(frame.data()), frame.size());
                const auto& obj = oh.get();

                if (obj.type != msgpack::type::MAP)
                {
                    continue;
                }

                uint64_t    id   = 0;
                std::string type;
                std::vector<uint8_t> data;

                for (uint32_t i = 0; i < obj.via.map.size; ++i)
                {
                    const auto& kv = obj.via.map.ptr[i];
                    std::string key = kv.key.as<std::string>();
                    if      (key == "id")   id   = kv.val.as<uint64_t>();
                    else if (key == "type") type = kv.val.as<std::string>();
                    else if (key == "data")
                    {
                        if (kv.val.type == msgpack::type::BIN)
                        {
                            const auto& bin = kv.val.via.bin;
                            data.assign(
                                reinterpret_cast<const uint8_t*>(bin.ptr),
                                reinterpret_cast<const uint8_t*>(bin.ptr) + bin.size);
                        }
                    }
                }

                auto replyFn = [this, id](bool ok, std::vector<uint8_t> result, std::string error)
                {
                    SendResponse(id, ok, std::move(result), std::move(error));
                };

                m_requestHandler(id, type, data, std::move(replyFn));
            }
            catch (...) { /* Malformed frame — skip. */ }
        }
    }

    void PipeClient::Stop()
    {
        m_stop.store(true, std::memory_order_release);
        if (m_pipe)
        {
            CancelIoEx(m_pipe.get(), nullptr);
        }
    }

    void PipeClient::SendResponse(
        uint64_t id, bool ok, std::vector<uint8_t> data, std::string error)
    {
        auto payload = SerializeResponse(id, ok, data, error);
        std::lock_guard lock(m_writeMutex);
        WriteFrame(m_pipe.get(), payload);
    }

    bool PipeClient::ReadFrame(void* buf, DWORD bytes)
    {
        // Delegate to the free-function overload using our pipe handle.
        std::vector<uint8_t> tmp;
        return ::ProximaIpc::ReadFrame(m_pipe.get(), tmp);
    }

    bool PipeClient::WriteFrame(const void* buf, DWORD bytes)
    {
        std::vector<uint8_t> tmp(static_cast<const uint8_t*>(buf),
                                  static_cast<const uint8_t*>(buf) + bytes);
        return ::ProximaIpc::WriteFrame(m_pipe.get(), tmp);
    }
}
