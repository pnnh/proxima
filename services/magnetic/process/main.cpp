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
#include "../ipc/pipe_channel.h"
#include "../ipc/ipc_protocol.h"
#include "model_loader.h"
#include "../model_loader/analysis_engine.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <msgpack.hpp>
#include <sstream>
#include <stdexcept>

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

struct TextAnalysisResult
{
    std::vector<std::string> tags;
    std::string              summary;
    std::string              language;
};

struct ImageAnalysisResult
{
    std::vector<std::string> tags;
    std::string              description;
    double                   confidence = 0.0;
};

// Serialize a TextAnalysisResult into MessagePack bytes.
static std::vector<uint8_t> PackTextResult(const TextAnalysisResult& r)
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
static std::vector<uint8_t> PackImageResult(const ImageAnalysisResult& r)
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

static std::string TruncateToTokenBudget(const std::string& text, int maxChars)
{
    if (static_cast<int>(text.size()) <= maxChars)
    {
        return text;
    }

    std::string truncated = text.substr(0, static_cast<size_t>(maxChars));
    const size_t lastSpace = truncated.rfind(' ');
    if (lastSpace != std::string::npos)
    {
        truncated.resize(lastSpace);
    }
    truncated += "\n...[truncated]";
    return truncated;
}

static std::vector<std::string> ParseTagLine(const std::string& line)
{
    std::vector<std::string> tags;
    std::istringstream ss(line);
    std::string token;
    while (std::getline(ss, token, ','))
    {
        const auto start = token.find_first_not_of(" \t\r\n");
        const auto end = token.find_last_not_of(" \t\r\n");
        if (start != std::string::npos)
        {
            tags.push_back(token.substr(start, end - start + 1));
        }
    }
    return tags;
}

static std::string DetectLanguageHeuristic(const std::string& text)
{
    size_t nonAscii = 0;
    for (const unsigned char c : text)
    {
        if (c > 127)
        {
            ++nonAscii;
        }
    }
    return (nonAscii * 10 > text.size()) ? "zh" : "en";
}

static TextAnalysisResult AnalyzeTextFile(WorkerAI::ModelLoader& modelLoader, const std::wstring& filePath)
{
    const std::string content = ReadTextFile(filePath);
    if (content.empty())
    {
        throw std::runtime_error("Empty or unreadable file.");
    }

    const std::string snippet = TruncateToTokenBudget(content, 1500);
    const std::string tagPrompt =
        "Extract 5 to 10 comma-separated keyword tags from the following text. "
        "Output only the tags, nothing else.\n\n"
        "Text:\n" + snippet + "\n\nTags:";
    const std::string summaryPrompt =
        "Summarize the following text in one sentence.\n\n"
        "Text:\n" + snippet + "\n\nSummary:";

    TextAnalysisResult result;
    result.tags = ParseTagLine(WorkerAI::DoInference(
        modelLoader.Model(), modelLoader.Context(), tagPrompt, 128));
    result.summary = WorkerAI::DoInference(
        modelLoader.Model(), modelLoader.Context(), summaryPrompt, 128);
    result.language = DetectLanguageHeuristic(snippet);
    return result;
}

static ImageAnalysisResult AnalyzeImageFile(WorkerAI::ModelLoader& modelLoader, const std::wstring& filePath)
{
    const char* clipModelPath = std::getenv("MAGNETIC_CLIP_MODEL");

    ImageAnalysisResult result;
    result.tags = { "image", "llava" };

    if (!clipModelPath || clipModelPath[0] == '\0')
    {
        result.description = "[error: MAGNETIC_CLIP_MODEL is not set]";
        return result;
    }

    result.description = WorkerAI::AnalyzeImageLLaVA(
        modelLoader.Model(),
        modelLoader.Context(),
        std::filesystem::path(filePath),
        "Describe the image briefly and mention the most important visible details.",
        clipModelPath,
        256);
    result.confidence = result.description.rfind("[error:", 0) == 0 ? 0.0 : 0.75;
    return result;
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
                    if (!modelLoader.IsLoaded())
                    {
                        reply(false, {}, "No model loaded.");
                        return;
                    }
                    const auto result = AnalyzeTextFile(modelLoader, filePath);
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
                    if (!modelLoader.IsLoaded())
                    {
                        reply(false, {}, "No model loaded.");
                        return;
                    }
                    const auto result = AnalyzeImageFile(modelLoader, filePath);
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


