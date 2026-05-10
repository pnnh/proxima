#include "pch.h"
#include "WorkerManager.h"
#if __has_include("WorkerManager.g.cpp")
#include "WorkerManager.g.cpp"
#endif

#include <msgpack.hpp>

namespace winrt::CppWinRTComponent::implementation
{
    // -----------------------------------------------------------------------
    // Destructor
    // -----------------------------------------------------------------------
    WorkerManager::~WorkerManager()
    {
        Shutdown();
    }

    // -----------------------------------------------------------------------
    // Public interface
    // -----------------------------------------------------------------------
    void WorkerManager::Initialize()
    {
        // Idempotency guard — call Shutdown() first to restart.
        if (m_jobObject)
        {
            return;
        }

        // Reset crash counter when user re-initializes after a WorkerFailed event.
        m_restartCount.store(0, std::memory_order_relaxed);
        m_shuttingDown.store(false, std::memory_order_release);

        // 1. Create Job Object with KILL_ON_JOB_CLOSE so the worker is
        //    automatically terminated when the UI process exits and its last
        //    handle to the Job Object is closed.
        m_jobObject.reset(CreateJobObjectW(nullptr, nullptr));
        if (!m_jobObject)
        {
            winrt::throw_last_error();
        }

        JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
        jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(m_jobObject.get(),
                                     JobObjectExtendedLimitInformation,
                                     &jeli, sizeof(jeli)))
        {
            winrt::throw_last_error();
        }

        // 3. Generate a unique pipe name.
        m_pipeName = L"\\\\.\\pipe\\proxima-worker-"
            + std::to_wstring(GetCurrentProcessId())
            + L"-"
            + std::to_wstring(GetTickCount64());

        // 4. Start the pipe server (creates the server end and waits for client
        //    asynchronously on a background thread).
        m_pipeServer.SetResponseHandler(
            [this](ProximaIpc::PipeServer::Response response)
            {
                PendingCallback cb;
                {
                    std::lock_guard<std::mutex> lock(m_pendingMutex);
                    auto it = m_pending.find(response.id);
                    if (it != m_pending.end())
                    {
                        cb = std::move(it->second);
                        m_pending.erase(it);
                    }
                }
                if (cb)
                {
                    cb(response.ok, std::move(response.data), std::move(response.error));
                }
            });
        m_pipeServer.Start(m_pipeName);

        // 5. Launch the worker process.
        LaunchWorkerInternal();
    }

    void WorkerManager::Shutdown()
    {
        m_shuttingDown.store(true, std::memory_order_release);

        // Extract the wait handle under the lock so we can unregister it
        // safely outside the lock (UnregisterWaitEx may block).
        HANDLE waitHandle = nullptr;
        {
            auto lock = winrt::slim_lock_guard(m_mutex);
            waitHandle = m_waitHandle;
            m_waitHandle = nullptr;
        }

        if (waitHandle)
        {
            // INVALID_HANDLE_VALUE: block until any in-flight callbacks finish.
            // This guarantees that WaitCallbackThunk will not execute after this
            // returns, making it safe to destroy member data.
            UnregisterWaitEx(waitHandle, INVALID_HANDLE_VALUE);
        }

        // Terminate the worker if it is still alive.
        {
            auto lock = winrt::slim_lock_guard(m_mutex);
            if (m_processHandle)
            {
                TerminateProcess(m_processHandle.get(), 0);
                WaitForSingleObject(m_processHandle.get(), 3000);
                m_processHandle.reset();
            }
        }

        m_pipeServer.Stop();
    }

    int32_t WorkerManager::MaxRestartCount() const noexcept
    {
        return m_maxRestartCount;
    }

    void WorkerManager::MaxRestartCount(int32_t value) noexcept
    {
        m_maxRestartCount = value;
    }

    int32_t WorkerManager::RestartCount() const noexcept
    {
        return m_restartCount.load(std::memory_order_relaxed);
    }

    winrt::hstring WorkerManager::PipeName() const noexcept
    {
        return winrt::hstring{ m_pipeName };
    }

    // -----------------------------------------------------------------------
    // Events
    // -----------------------------------------------------------------------
    winrt::event_token WorkerManager::WorkerStarted(
        Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler)
    {
        return m_workerStarted.add(handler);
    }
    void WorkerManager::WorkerStarted(winrt::event_token const& token) noexcept
    {
        m_workerStarted.remove(token);
    }

    winrt::event_token WorkerManager::WorkerStopped(
        Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler)
    {
        return m_workerStopped.add(handler);
    }
    void WorkerManager::WorkerStopped(winrt::event_token const& token) noexcept
    {
        m_workerStopped.remove(token);
    }

    winrt::event_token WorkerManager::WorkerCrashed(
        Windows::Foundation::TypedEventHandler<CppWinRTComponent::WorkerManager,
                                               CppWinRTComponent::WorkerCrashInfo> const& handler)
    {
        return m_workerCrashed.add(handler);
    }
    void WorkerManager::WorkerCrashed(winrt::event_token const& token) noexcept
    {
        m_workerCrashed.remove(token);
    }

    winrt::event_token WorkerManager::WorkerFailed(
        Windows::Foundation::EventHandler<Windows::Foundation::IInspectable> const& handler)
    {
        return m_workerFailed.add(handler);
    }
    void WorkerManager::WorkerFailed(winrt::event_token const& token) noexcept
    {
        m_workerFailed.remove(token);
    }

    // -----------------------------------------------------------------------
    // Private helpers
    // -----------------------------------------------------------------------
    void WorkerManager::LaunchWorkerInternal()
    {
        // Derive WorkerProcess.exe path from the current executable's directory.
        wchar_t exePath[MAX_PATH]{};
        if (!GetModuleFileNameW(nullptr, exePath, MAX_PATH))
        {
            winrt::throw_last_error();
        }

        wchar_t* lastSlash = wcsrchr(exePath, L'\\');
        if (!lastSlash)
        {
            winrt::throw_hresult(E_UNEXPECTED);
        }

        constexpr wchar_t kWorkerName[] = L"WorkerProcess.exe";
        const size_t remainingChars = MAX_PATH - static_cast<size_t>(lastSlash - exePath) - 1;
        if (wcslen(kWorkerName) >= remainingChars)
        {
            winrt::throw_hresult(E_UNEXPECTED);
        }
        wcscpy_s(lastSlash + 1, remainingChars, kWorkerName);

        // Build command line: WorkerProcess.exe --pipe <pipeName>
        // Must be a mutable buffer; CreateProcess may modify it.
        std::wstring cmdLine = std::wstring(exePath) + L" --pipe " + m_pipeName;

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;

        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(
                exePath,
                cmdLine.data(),
                nullptr,   // default process security
                nullptr,   // default thread security
                FALSE,     // do not inherit handles
                CREATE_NO_WINDOW,
                nullptr,   // inherit environment
                nullptr,   // inherit working directory
                &si,
                &pi))
        {
            winrt::throw_last_error();
        }

        // Close the thread handle immediately; we only care about the process.
        CloseHandle(pi.hThread);
        m_processHandle.reset(pi.hProcess);

        // Assign the new process to the Job Object.
        AssignProcessToJobObject(m_jobObject.get(), m_processHandle.get());

        // Register an async wait for process exit.
        HANDLE waitHandle = nullptr;
        RegisterWaitForSingleObject(
            &waitHandle,
            m_processHandle.get(),
            WaitCallbackThunk,
            this,       // raw this; lifetime guaranteed by Shutdown/destructor
            INFINITE,
            WT_EXECUTEONLYONCE);

        {
            auto lock = winrt::slim_lock_guard(m_mutex);
            m_waitHandle = waitHandle;
        }

        // Notify listeners that the worker has started.
        m_workerStarted(*this, nullptr);
    }

    void WorkerManager::OnWorkerExited(DWORD exitCode) noexcept
    {
        if (m_shuttingDown.load(std::memory_order_acquire))
        {
            // Intentional shutdown — fire WorkerStopped.
            m_workerStopped(*this, nullptr);
            return;
        }

        if (exitCode != 0)
        {
            // Unexpected crash — fire WorkerCrashed and schedule a restart.
            CppWinRTComponent::WorkerCrashInfo info{ static_cast<int32_t>(exitCode) };
            m_workerCrashed(*this, info);

            const int32_t attempt = m_restartCount.fetch_add(1, std::memory_order_relaxed) + 1;
            if (attempt > m_maxRestartCount)
            {
                // Exceeded consecutive crash limit.
                OutputDebugStringW((L"[WorkerManager] Crash limit reached after " +
                    std::to_wstring(attempt - 1) + L" restarts. Giving up.\n").c_str());
                m_workerFailed(*this, nullptr);
                return;
            }

            // Exponential back-off: 1 s / 2 s / 4 s / 8 s / … capped at 30 s.
            constexpr uint32_t kMaxDelayMs = 30000u;
            const uint32_t delayMs = std::min(
                1000u << static_cast<uint32_t>(std::min(attempt - 1, 4)),
                kMaxDelayMs);

            OutputDebugStringW((L"[WorkerManager] Worker crashed (exit=" +
                std::to_wstring(exitCode) + L"), restarting in " +
                std::to_wstring(delayMs) + L" ms (attempt " +
                std::to_wstring(attempt) + L").\n").c_str());

            RestartAfterDelay(delayMs);
        }
        else
        {
            // Clean exit without a Shutdown() call — treat as stopped.
            m_workerStopped(*this, nullptr);
        }
    }

    winrt::fire_and_forget WorkerManager::RestartAfterDelay(uint32_t delayMs)
    {
        // Keep the object alive for the duration of the delay.
        auto strong = get_strong();

        co_await winrt::resume_after(std::chrono::milliseconds(delayMs));

        if (strong->m_shuttingDown.load(std::memory_order_acquire))
        {
            co_return;
        }

        // Regenerate the pipe name for the new worker instance.
        strong->m_pipeName = L"\\\\.\\pipe\\proxima-worker-"
            + std::to_wstring(GetCurrentProcessId())
            + L"-"
            + std::to_wstring(GetTickCount64());

        // Restart the pipe server with the new name.
        strong->m_pipeServer.Stop();
        strong->m_pipeServer.Start(strong->m_pipeName);

        try
        {
            strong->LaunchWorkerInternal();
        }
        catch (...)
        {
            OutputDebugStringW(L"[WorkerManager] Failed to restart worker process.\n");
        }
    }

    // Static thread-pool callback: `lpParameter` is a raw `WorkerManager*`.
    // The object is guaranteed alive because Shutdown()/destructor blocks in
    // UnregisterWaitEx(INVALID_HANDLE_VALUE) until this function returns.
    /*static*/
    VOID CALLBACK WorkerManager::WaitCallbackThunk(
        PVOID lpParameter, BOOLEAN /*timerOrWaitFired*/) noexcept
    {
        auto* self = static_cast<WorkerManager*>(lpParameter);

        DWORD exitCode = 0;
        GetExitCodeProcess(self->m_processHandle.get(), &exitCode);

        // Clean up the wait registration (non-blocking; we are the callback).
        HANDLE waitHandle = nullptr;
        {
            auto lock = winrt::slim_lock_guard(self->m_mutex);
            waitHandle = self->m_waitHandle;
            self->m_waitHandle = nullptr;
        }
        if (waitHandle)
        {
            // nullptr: do not wait for other callbacks (there are none for
            // WT_EXECUTEONLYONCE, and calling with INVALID_HANDLE_VALUE here
            // would deadlock since we are on the callback thread).
            UnregisterWaitEx(waitHandle, nullptr);
        }

        self->OnWorkerExited(exitCode);
    }

    // -----------------------------------------------------------------------
    // AI analysis async methods
    // -----------------------------------------------------------------------

    // Internal: send a request and resume the coroutine when the response arrives.
    Windows::Foundation::IAsyncOperation<CppWinRTComponent::AnalysisResult>
        WorkerManager::SendAnalysisRequestAsync(
            std::string_view requestType,
            winrt::hstring filePath)
    {
        if (!m_pipeServer.IsConnected())
        {
            throw winrt::hresult_error(E_NOT_VALID_STATE,
                L"Worker is not connected. Call Initialize() first.");
        }

        // Encode the file path as raw wchar_t bytes — matches WorkerProcess decoding.
        const std::wstring wpath{ filePath };
        std::vector<uint8_t> data(
            reinterpret_cast<const uint8_t*>(wpath.data()),
            reinterpret_cast<const uint8_t*>(wpath.data()) + wpath.size() * sizeof(wchar_t));

        // Allocate a request ID and register a promise.
        uint64_t requestId = 0;
        {
            std::lock_guard<std::mutex> lock(m_pendingMutex);
            requestId = m_nextRequestId++;
        }

        // Create a Win32 event to signal coroutine completion.
        wil::unique_event completionEvent(wil::EventOptions::None);
        bool responseOk = false;
        std::vector<uint8_t> responseData;
        std::string responseError;

        {
            std::lock_guard<std::mutex> lock(m_pendingMutex);
            m_pending[requestId] =
                [&responseOk, &responseData, &responseError, &completionEvent](
                    bool ok, std::vector<uint8_t> data_, std::string error_)
                {
                    responseOk = ok;
                    responseData = std::move(data_);
                    responseError = std::move(error_);
                    completionEvent.SetEvent();
                };
        }

        try
        {
            m_pipeServer.Send(requestId, requestType, std::move(data));
        }
        catch (...)
        {
            // Remove the pending entry on send failure.
            std::lock_guard<std::mutex> lock(m_pendingMutex);
            m_pending.erase(requestId);
            throw;
        }

        // Await the event on a background thread.
        co_await winrt::resume_background();
        completionEvent.wait();

        if (!responseOk)
        {
            throw winrt::hresult_error(E_FAIL,
                winrt::to_hstring(responseError));
        }

        // Decode the MessagePack payload into AnalysisResult.
        CppWinRTComponent::AnalysisResult result{};
        try
        {
            auto oh = msgpack::unpack(
                reinterpret_cast<const char*>(responseData.data()),
                responseData.size());
            auto obj = oh.get();
            auto& map = obj.via.map;
            for (uint32_t i = 0; i < map.size; ++i)
            {
                const auto& k = map.ptr[i].key.as<std::string>();
                const auto& v = map.ptr[i].val;
                if (k == "tags")
                {
                    const auto tags = v.as<std::vector<std::string>>();
                    std::wstring joined;
                    for (const auto& t : tags)
                    {
                        if (!joined.empty()) joined += L' ';
                        joined += winrt::to_hstring(t);
                    }
                    result.Tags = winrt::hstring{ joined };
                }
                else if (k == "summary" || k == "description")
                {
                    result.Description = winrt::to_hstring(v.as<std::string>());
                }
                else if (k == "language")
                {
                    result.Language = winrt::to_hstring(v.as<std::string>());
                }
                else if (k == "confidence")
                {
                    result.Confidence = v.as<double>();
                }
            }
        }
        catch (const std::exception&)
        {
            // Partial or malformed payload: return what we have.
        }

        co_return result;
    }

    Windows::Foundation::IAsyncOperation<CppWinRTComponent::AnalysisResult>
        WorkerManager::AnalyzeImageAsync(winrt::hstring filePath)
    {
        return SendAnalysisRequestAsync(ProximaIpc::kTypeAnalyzeImage, filePath);
    }

    Windows::Foundation::IAsyncOperation<CppWinRTComponent::AnalysisResult>
        WorkerManager::AnalyzeTextAsync(winrt::hstring filePath)
    {
        return SendAnalysisRequestAsync(ProximaIpc::kTypeAnalyzeText, filePath);
    }

    Windows::Foundation::IAsyncOperation<winrt::hstring>
        WorkerManager::GenerateAsync(winrt::hstring prompt)
    {
        if (!m_pipeServer.IsConnected())
        {
            throw winrt::hresult_error(E_NOT_VALID_STATE,
                L"Worker is not connected. Call Initialize() first.");
        }

        // Payload: raw UTF-8 bytes of the prompt string.
        const std::string utf8 = winrt::to_string(prompt);
        std::vector<uint8_t> data(
            reinterpret_cast<const uint8_t*>(utf8.data()),
            reinterpret_cast<const uint8_t*>(utf8.data()) + utf8.size());

        uint64_t requestId = 0;
        {
            std::lock_guard<std::mutex> lock(m_pendingMutex);
            requestId = m_nextRequestId++;
        }

        wil::unique_event completionEvent(wil::EventOptions::None);
        bool responseOk = false;
        std::vector<uint8_t> responseData;
        std::string responseError;

        {
            std::lock_guard<std::mutex> lock(m_pendingMutex);
            m_pending[requestId] =
                [&responseOk, &responseData, &responseError, &completionEvent](
                    bool ok, std::vector<uint8_t> d, std::string err)
                {
                    responseOk = ok;
                    responseData = std::move(d);
                    responseError = std::move(err);
                    completionEvent.SetEvent();
                };
        }

        try
        {
            m_pipeServer.Send(requestId, ProximaIpc::kTypeGenerate, std::move(data));
        }
        catch (...)
        {
            std::lock_guard<std::mutex> lock(m_pendingMutex);
            m_pending.erase(requestId);
            throw;
        }

        co_await winrt::resume_background();
        completionEvent.wait();

        if (!responseOk)
        {
            throw winrt::hresult_error(E_FAIL, winrt::to_hstring(responseError));
        }

        // Response data is raw UTF-8 generated text.
        const std::string generated(
            reinterpret_cast<const char*>(responseData.data()), responseData.size());
        co_return winrt::to_hstring(generated);
    }
}
