using CppWinRTComponent;
using System;
using System.Diagnostics;
using System.Threading.Tasks;

namespace CsWinRTApp.Services
{
    /// <summary>
    /// Singleton service that manages the WorkerProcess lifetime.
    /// Wraps the native WorkerManager WinRT class exposed via CppWinRTProjection.
    /// </summary>
    public sealed class WorkerService
    {
        // ----------------------------------------------------------------
        // Singleton
        // ----------------------------------------------------------------
        private static readonly Lazy<WorkerService> s_instance =
            new Lazy<WorkerService>(() => new WorkerService());

        public static WorkerService Instance => s_instance.Value;

        // ----------------------------------------------------------------
        // State
        // ----------------------------------------------------------------
        private readonly WorkerManager _manager;
        private bool _initialized;

        // ----------------------------------------------------------------
        // Events (re-exposed for UI layer)
        // ----------------------------------------------------------------

        /// <summary>Raised when the worker process starts successfully.</summary>
        public event EventHandler? WorkerStarted;

        /// <summary>Raised when the worker process exits cleanly.</summary>
        public event EventHandler? WorkerStopped;

        /// <summary>Raised when the worker crashes; carries the exit code.</summary>
        public event EventHandler<int>? WorkerCrashed;

        /// <summary>
        /// Raised when consecutive crashes exceed <see cref="MaxRestartCount"/>.
        /// No further automatic restart is attempted.
        /// </summary>
        public event EventHandler? WorkerFailed;

        // ----------------------------------------------------------------
        // Configuration
        // ----------------------------------------------------------------

        /// <summary>Maximum consecutive crash restarts before giving up (default 5).</summary>
        public int MaxRestartCount
        {
            get => _manager.MaxRestartCount;
            set => _manager.MaxRestartCount = value;
        }

        /// <summary>Number of restarts performed since the last <see cref="Start"/> call.</summary>
        public int RestartCount => _manager.RestartCount;

        /// <summary>Named Pipe name currently used to communicate with the worker.</summary>
        public string PipeName => _manager.PipeName;

        // ----------------------------------------------------------------
        // Constructor
        // ----------------------------------------------------------------
        private WorkerService()
        {
            _manager = new WorkerManager();

            _manager.WorkerStarted += (_, _) =>
            {
                Debug.WriteLine("[WorkerService] Worker started.");
                WorkerStarted?.Invoke(this, EventArgs.Empty);
            };

            _manager.WorkerStopped += (_, _) =>
            {
                Debug.WriteLine("[WorkerService] Worker stopped.");
                WorkerStopped?.Invoke(this, EventArgs.Empty);
            };

            _manager.WorkerCrashed += (_, info) =>
            {
                Debug.WriteLine($"[WorkerService] Worker crashed with exit code {info.ExitCode}.");
                WorkerCrashed?.Invoke(this, info.ExitCode);
            };

            _manager.WorkerFailed += (_, _) =>
            {
                Debug.WriteLine("[WorkerService] Worker exceeded restart limit. Manual intervention required.");
                WorkerFailed?.Invoke(this, EventArgs.Empty);
            };
        }

        // ----------------------------------------------------------------
        // Lifecycle
        // ----------------------------------------------------------------

        /// <summary>
        /// Launches the worker process and sets up the Named Pipe channel.
        /// Safe to call multiple times (idempotent while the worker is running).
        /// </summary>
        public void Start()
        {
            if (_initialized)
            {
                return;
            }

            try
            {
                _manager.Initialize();
                _initialized = true;
                Debug.WriteLine($"[WorkerService] Initialized. Pipe: {_manager.PipeName}");
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[WorkerService] Failed to initialize WorkerManager: {ex.Message}");
                throw;
            }
        }

        /// <summary>
        /// Stops the worker process and releases all resources.
        /// Should be called when the application window closes.
        /// </summary>
        public void Stop()
        {
            if (!_initialized)
            {
                return;
            }

            try
            {
                _manager.Shutdown();
                _initialized = false;
                Debug.WriteLine("[WorkerService] Shutdown complete.");
            }
            catch (Exception ex)
            {
                Debug.WriteLine($"[WorkerService] Error during shutdown: {ex.Message}");
            }
        }

        // ----------------------------------------------------------------
        // AI analysis
        // ----------------------------------------------------------------

        /// <summary>
        /// Sends an image analysis request to the worker process and awaits the result.
        /// The returned <see cref="AnalysisResult"/> contains Tags, Description, and Confidence.
        /// </summary>
        /// <param name="filePath">Absolute path to the image file on disk.</param>
        public async Task<AnalysisResult> AnalyzeImageAsync(string filePath)
        {
            if (!_initialized)
            {
                throw new InvalidOperationException("WorkerService is not started. Call Start() first.");
            }
            return await _manager.AnalyzeImageAsync(filePath).AsTask();
        }

        /// <summary>
        /// Sends a text analysis request to the worker process and awaits the result.
        /// The returned <see cref="AnalysisResult"/> contains Tags, Description, and Language.
        /// </summary>
        /// <param name="filePath">Absolute path to the text file on disk.</param>
        public async Task<AnalysisResult> AnalyzeTextAsync(string filePath)
        {
            if (!_initialized)
            {
                throw new InvalidOperationException("WorkerService is not started. Call Start() first.");
            }
            return await _manager.AnalyzeTextAsync(filePath).AsTask();
        }

        /// <summary>
        /// Sends a raw prompt to the worker process and returns the generated text.
        /// The model must be loaded in the worker process.
        /// </summary>
        /// <param name="prompt">The prompt text to send to the model.</param>
        public async Task<string> GenerateAsync(string prompt)
        {
            if (!_initialized)
            {
                throw new InvalidOperationException("WorkerService is not started. Call Start() first.");
            }
            return await _manager.GenerateAsync(prompt).AsTask();
        }
    }
}
