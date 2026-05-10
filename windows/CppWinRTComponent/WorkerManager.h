#pragma once

#include "WorkerManager.g.h"
#include <wil/resource.h>
#include "../common/pipe_channel.h"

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

    private:
        void LaunchWorkerInternal();
        void OnWorkerExited(DWORD exitCode) noexcept;
        winrt::fire_and_forget RestartAfterDelay(uint32_t delayMs);

        // Thread-pool wait callback: fires when the worker process exits.
        static VOID CALLBACK WaitCallbackThunk(PVOID lpParameter, BOOLEAN timerOrWaitFired) noexcept;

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
