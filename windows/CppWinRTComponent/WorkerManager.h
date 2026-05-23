#pragma once

#include "WorkerManager.g.h"
#include <wil/resource.h>
#include "../gravity/pipe_channel.h"

#include <atomic>
#include <mutex>
#include <unordered_map>

namespace winrt::CppWinRTComponent::implementation
{
    struct WorkerManager : WorkerManagerT<WorkerManager>
    {
        WorkerManager() = default;
        ~WorkerManager();

        void Initialize();
        void Shutdown();

        int32_t MaxRestartCount() const noexcept;
        void MaxRestartCount(int32_t value) noexcept;
        int32_t RestartCount() const noexcept;
        winrt::hstring PipeName() const noexcept;

        winrt::event_token WorkerStarted(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void WorkerStarted(winrt::event_token const& token) noexcept;

        winrt::event_token WorkerStopped(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void WorkerStopped(winrt::event_token const& token) noexcept;

        winrt::event_token WorkerCrashed(Windows::Foundation::TypedEventHandler<CppWinRTComponent::WorkerManager, CppWinRTComponent::WorkerCrashInfo> const& handler);
        void WorkerCrashed(winrt::event_token const& token) noexcept;

        winrt::event_token WorkerFailed(Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler);
        void WorkerFailed(winrt::event_token const& token) noexcept;

        Windows::Foundation::IAsyncOperation<CppWinRTComponent::AnalysisResult>
            AnalyzeImageAsync(winrt::hstring filePath);

        Windows::Foundation::IAsyncOperation<CppWinRTComponent::AnalysisResult>
            AnalyzeTextAsync(winrt::hstring filePath);

        Windows::Foundation::IAsyncOperation<winrt::hstring>
            GenerateAsync(winrt::hstring prompt);

    private:
        void LaunchWorkerInternal();
        void OnWorkerExited(DWORD exitCode) noexcept;
        winrt::fire_and_forget RestartAfterDelay(uint32_t delayMs);

        // Thread-pool wait callback: fires when the worker process exits.
        static VOID CALLBACK WaitCallbackThunk(PVOID lpParameter, BOOLEAN timerOrWaitFired) noexcept;

        // Sends filePath as raw wchar_t bytes and awaits the response.
        Windows::Foundation::IAsyncOperation<CppWinRTComponent::AnalysisResult>
            SendAnalysisRequestAsync(std::string_view requestType, winrt::hstring filePath);

        // Job Object: ensures worker is killed when the UI process exits.
        wil::unique_handle m_jobObject;

        // Worker process handle.
        wil::unique_handle m_processHandle;

        // RegisterWaitForSingleObject handle; nullptr when not active.
        // Protected by m_mutex.
        HANDLE m_waitHandle{ nullptr };

        std::wstring m_pipeName;

        std::atomic<bool>    m_shuttingDown{ false };
        std::atomic<int32_t> m_restartCount{ 0 };
        int32_t              m_maxRestartCount{ 5 };

        winrt::slim_mutex m_mutex;

        // Named Pipe server — created before the worker is launched so the
        // server end exists by the time the worker tries to connect.
        ProximaIpc::PipeServer m_pipeServer;

        // Pending analysis requests: request-id → completion callback.
        // The callback receives (ok, msgpack-payload, error-string).
        using PendingCallback = std::function<void(bool, std::vector<uint8_t>, std::string)>;
        std::mutex m_pendingMutex;
        uint64_t   m_nextRequestId{ 1 };
        std::unordered_map<uint64_t, PendingCallback> m_pending;

        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> m_workerStarted;
        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> m_workerStopped;
        winrt::event<Windows::Foundation::TypedEventHandler<CppWinRTComponent::WorkerManager, CppWinRTComponent::WorkerCrashInfo>> m_workerCrashed;
        winrt::event<Windows::Foundation::EventHandler<Windows::Foundation::IInspectable>> m_workerFailed;
    };
}

namespace winrt::CppWinRTComponent::factory_implementation
{
    struct WorkerManager : WorkerManagerT<WorkerManager, implementation::WorkerManager>
    {
    };
}
