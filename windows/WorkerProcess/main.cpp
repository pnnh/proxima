#include "pch.h"
#include "../common/pipe_channel.h"
#include "../common/ipc_protocol.h"

// Parse --pipe <name> from command line arguments.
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

    ProximaIpc::PipeClient client;

    // Register the request dispatcher.
    client.SetRequestHandler(
        [](uint64_t id,
           const std::string& type,
           const std::vector<uint8_t>& /*data*/,
           std::function<void(bool, std::vector<uint8_t>, std::string)> reply)
        {
            if (type == ProximaIpc::kTypePing)
            {
                reply(true, {}, {});
            }
            else if (type == ProximaIpc::kTypeAnalyzeImage ||
                     type == ProximaIpc::kTypeAnalyzeText)
            {
                // TODO (proxima-c9k / proxima-4rl): dispatch to the llama.cpp
                // inference engine. For now return a placeholder response.
                reply(false, {}, "not implemented");
            }
            else if (type == ProximaIpc::kTypeCancel)
            {
                // TODO (proxima-quk): implement cancellation.
                reply(true, {}, {});
            }
            else
            {
                reply(false, {}, "unknown request type: " + type);
            }
        });

    // Connect to the Named Pipe server (created by WorkerManager).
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

    // Blocking message loop; returns when the pipe is disconnected or Stop() fires.
    client.Run();

    OutputDebugStringW(L"[WorkerProcess] Pipe disconnected. Exiting cleanly.\n");
    winrt::uninit_apartment();
    return 0;
}

