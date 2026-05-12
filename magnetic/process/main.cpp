#include "pch.h"
// UTF-8 to wstring helper
static std::wstring Utf8ToWide(const std::string& s)
{
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(len - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), len);
    return w;
}
#include "../common/pipe_channel.h"
#include "../common/ipc_protocol.h"
#include "model_loader.h"
#include "analysis_engine.h"

#include <fstream>
#include <iterator>
#include <msgpack.hpp>

// -----------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------

static std::wstring ParsePipeArg(int argc, wchar_t* argv[])
{
    for (int i = 1; i < argc - 1; ++i)
    {
        if (std::wstring_view(argv[i]) == L"--pipe")
        {
            return argv[i + 1];
        }
    }
    return {};
}

// Serialize a TextAnalysisResult into MessagePack bytes.
static std::vector<uint8_t> PackTextResult(
    const WorkerAI::TextAnalysisResult& r)
{
    msgpack::sbuffer buf;
    msgpack::packer<msgpack::sbuffer> pk(buf);
    pk.pack_map(3);
    pk.pack(std::string("tags"));
    pk.pack(r.tags);
    pk.pack(std::string("summary"));
    pk.pack(r.summary);
    pk.pack(std::string("language"));
    pk.pack(r.language);
    return { reinterpret_cast<const uint8_t*>(buf.data()),
             reinterpret_cast<const uint8_t*>(buf.data()) + buf.size() };
}

// Serialize an ImageAnalysisResult into MessagePack bytes.
static std::vector<uint8_t> PackImageResult(
    const WorkerAI::ImageAnalysisResult& r)
{
    msgpack::sbuffer buf;
    msgpack::packer<msgpack::sbuffer> pk(buf);
    pk.pack_map(3);
    pk.pack(std::string("tags"));
    pk.pack(r.tags);
    pk.pack(std::string("description"));
    pk.pack(r.description);
    pk.pack(std::string("confidence"));
    pk.pack(r.confidence);
    return { reinterpret_cast<const uint8_t*>(buf.data()),
             reinterpret_cast<const uint8_t*>(buf.data()) + buf.size() };
}

// Read a UTF-8 text file; returns empty string on error.
static std::string ReadTextFile(const std::wstring& wpath)
{
    const std::string path(wpath.begin(), wpath.end());
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return {};
    return std::string(
        std::istreambuf_iterator<char>(ifs),
        std::istreambuf_iterator<char>());
}

// -----------------------------------------------------------------------
// Main
// -----------------------------------------------------------------------

int wmain(int argc, wchar_t* argv[])
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    std::wstring pipeName = ParsePipeArg(argc, argv);
    if (pipeName.empty())
    {
        OutputDebugStringW(L"[WorkerProcess] Missing --pipe argument. Exiting.\n");
        return 1;
    }

    OutputDebugStringW((L"[WorkerProcess] Starting. Pipe: " + pipeName + L"\n").c_str());

    // ---- Model initialisation ----
    // A single ModelLoader is shared across all requests (single-threaded).
    const WorkerAI::Backend backend = WorkerAI::DetectBestBackend();
    OutputDebugStringW((std::wstring(L"[WorkerProcess] Selected backend: ") +
        Utf8ToWide(
            WorkerAI::BackendName(backend)) + L"\n").c_str());

    WorkerAI::ModelLoader modelLoader;

    // Attempt to load the default text model on startup; failure is non-fatal —
    // analyse_image/analyse_text will return error if no model is loaded.
    constexpr const char* kDefaultTextModel = "text-model.gguf";
    try
    {
        modelLoader.Load(kDefaultTextModel, backend);
        OutputDebugStringW(L"[WorkerProcess] Text model loaded.\n");
    }
    catch (const std::exception& ex)
    {
        OutputDebugStringW((std::wstring(L"[WorkerProcess] Text model not found: ") +
            Utf8ToWide(ex.what()) +
            L"\n").c_str());
    }

    // ---- Request dispatcher (runs on this thread; serialises all inference) ----
    ProximaIpc::PipeClient client;

    client.SetRequestHandler(
        [&modelLoader](
            uint64_t /*id*/,
            const std::string& type,
            const std::vector<uint8_t>& data,
            std::function<void(bool, std::vector<uint8_t>, std::string)> reply)
        {
            if (type == ProximaIpc::kTypePing)
            {
                reply(true, {}, {});
                return;
            }

            // generate: payload is raw UTF-8 prompt text.
            if (type == ProximaIpc::kTypeGenerate)
            {
                try
                {
                    if (!modelLoader.IsLoaded())
                    {
                        reply(false, {}, "No model loaded.");
                        return;
                    }
                    const std::string prompt(
                        reinterpret_cast<const char*>(data.data()), data.size());
                    const std::string generated = WorkerAI::DoInference(
                        modelLoader.Model(), modelLoader.Context(), prompt, 512);
                    const std::vector<uint8_t> out(
                        reinterpret_cast<const uint8_t*>(generated.data()),
                        reinterpret_cast<const uint8_t*>(generated.data()) + generated.size());
                    reply(true, out, {});
                }
                catch (const std::exception& ex)
                {
                    reply(false, {}, ex.what());
                }
                return;
            }

            // analyze_text / analyze_image: payload is raw wchar_t file path bytes.
            const std::wstring filePath(
                reinterpret_cast<const wchar_t*>(data.data()),
                data.size() / sizeof(wchar_t));

            if (type == ProximaIpc::kTypeAnalyzeText)
            {
                try
                {
                    const std::string content = ReadTextFile(filePath);
                    if (content.empty())
                    {
                        reply(false, {}, "Empty or unreadable file.");
                        return;
                    }
                    WorkerAI::TextAnalyzer analyzer(modelLoader);
                    const auto result = analyzer.Analyze(content);
                    reply(true, PackTextResult(result), {});
                }
                catch (const std::exception& ex)
                {
                    reply(false, {}, ex.what());
                }
                return;
            }

            if (type == ProximaIpc::kTypeAnalyzeImage)
            {
                try
                {
                    WorkerAI::ImageAnalyzer analyzer(modelLoader);
                    const auto result = analyzer.Analyze(filePath);
                    reply(true, PackImageResult(result), {});
                }
                catch (const std::exception& ex)
                {
                    reply(false, {}, ex.what());
                }
                return;
            }

            if (type == ProximaIpc::kTypeCancel)
            {
                reply(true, {}, {});
                return;
            }

            reply(false, {}, "unknown request type: " + type);
        });

    // ---- Connect to WorkerManager's Named Pipe server ----
    try
    {
        client.Connect(pipeName);
    }
    catch (...)
    {
        OutputDebugStringW(L"[WorkerProcess] Failed to connect to pipe. Exiting.\n");
        winrt::uninit_apartment();
        return 2;
    }

    OutputDebugStringW(L"[WorkerProcess] Connected to pipe. Entering message loop.\n");
    client.Run();

    OutputDebugStringW(L"[WorkerProcess] Pipe disconnected. Exiting cleanly.\n");
    winrt::uninit_apartment();
    return 0;
}


