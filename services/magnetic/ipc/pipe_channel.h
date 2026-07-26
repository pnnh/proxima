#pragma once

#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <wil/resource.h>
#include <msgpack.hpp>
#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <mutex>

#include "../common/ipc_protocol.h"

namespace ProximaIpc
{
    // -----------------------------------------------------------------------
    // PipeServer — created by WorkerManager (UI process).
    //
    // Lifecycle:
    //   PipeServer server;
    //   server.Start(pipeName);          // Creates the Named Pipe and waits for
    //                                    // one client connection asynchronously.
    //   server.Send(id, type, data);     // Enqueues a request to the worker.
    //   server.SetResponseHandler(cb);   // Called on the read thread for each
    //                                    // response received from the worker.
    //   server.Stop();                   // Disconnects and destroys I/O threads.
    // -----------------------------------------------------------------------
    class PipeServer
    {
    public:
        struct Response
        {
            uint64_t    id;
            bool        ok;
            std::vector<uint8_t> data;
            std::string error;
        };

        using ResponseHandler = std::function<void(Response)>;

        PipeServer() = default;
        ~PipeServer() { Stop(); }

        // Non-copyable.
        PipeServer(const PipeServer&) = delete;
        PipeServer& operator=(const PipeServer&) = delete;

        // Creates the Named Pipe and begins asynchronous connect.
        // Throws on failure.
        void Start(std::wstring_view pipeName);

        // Serializes and sends a request to the connected worker.
        // Throws if the pipe is not yet connected or if the write fails.
        void Send(uint64_t id, std::string_view type, std::vector<uint8_t> data = {});

        // Registers the callback invoked (on the read thread) for each response.
        void SetResponseHandler(ResponseHandler handler);

        // Disconnects and joins the I/O threads.
        void Stop();

        bool IsConnected() const noexcept { return m_connected.load(std::memory_order_acquire); }

    private:
        void ReadLoop();
        bool ReadExact(HANDLE pipe, void* buf, DWORD bytes);
        bool WriteExact(HANDLE pipe, const void* buf, DWORD bytes);

        wil::unique_handle    m_pipe;
        std::thread           m_readThread;
        std::atomic<bool>     m_connected{ false };
        std::atomic<bool>     m_stop{ false };
        ResponseHandler       m_responseHandler;
        std::mutex            m_writeMutex;
    };

    // -----------------------------------------------------------------------
    // PipeClient — used by WorkerProcess.
    //
    // Connects to an existing Named Pipe server and dispatches requests to a
    // registered handler.
    // -----------------------------------------------------------------------
    class PipeClient
    {
    public:
        struct Request
        {
            uint64_t    id;
            std::string type;
            std::vector<uint8_t> data;
        };

        using RequestHandler = std::function<void(
            uint64_t id,
            const std::string& type,
            const std::vector<uint8_t>& data,
            std::function<void(bool ok, std::vector<uint8_t> result, std::string error)> reply)>;

        PipeClient() = default;
        ~PipeClient() { Stop(); }

        PipeClient(const PipeClient&) = delete;
        PipeClient& operator=(const PipeClient&) = delete;

        // Connects to the server pipe (blocking, with retry for up to 5 s).
        // Throws on failure.
        void Connect(std::wstring_view pipeName);

        // Registers the handler called for every incoming request.
        void SetRequestHandler(RequestHandler handler);

        // Enters the synchronous read loop (blocks until Stop() or pipe break).
        void Run();

        // Signals the read loop to exit.
        void Stop();

    private:
        bool ReadExact(void* buf, DWORD bytes);
        bool WriteExact(const void* buf, DWORD bytes);
        void SendResponse(uint64_t id, bool ok, std::vector<uint8_t> data, std::string error);

        wil::unique_handle m_pipe;
        std::atomic<bool>  m_stop{ false };
        RequestHandler     m_requestHandler;
        std::mutex         m_writeMutex;
    };
}
