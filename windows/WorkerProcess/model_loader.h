#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <filesystem>
#include <stdexcept>

// Forward declarations to avoid including llama.h everywhere.
struct llama_model;
struct llama_context;

namespace WorkerAI
{
    /// <summary>
    /// Runtime GPU/CPU backend selection.
    /// Detection order: CUDA > DirectML > Vulkan > CPU.
    /// </summary>
    enum class Backend
    {
        CPU,
        Vulkan,
        DirectML,
        CUDA,
    };

    /// <summary>
    /// Detects the best available llama.cpp backend at runtime.
    /// </summary>
    Backend DetectBestBackend() noexcept;

    const char* BackendName(Backend b) noexcept;

    // -----------------------------------------------------------------------
    // ModelLoader — loads and holds a GGUF model for the lifetime of the
    // worker process.
    //
    // Model probe order:
    //   1. ./models                          (development working directory)
    //   2. %LOCALAPPDATA%\CsWinRTApp\models  (installed / production)
    //   3. ~/.cache/models                   (shared user cache)
    // -----------------------------------------------------------------------
    class ModelLoader
    {
    public:
        ModelLoader() = default;
        ~ModelLoader();

        // Non-copyable.
        ModelLoader(const ModelLoader&) = delete;
        ModelLoader& operator=(const ModelLoader&) = delete;

        /// <summary>
        /// Returns all candidate model directories in probe order.
        /// </summary>
        static std::vector<std::filesystem::path> CandidateDirectories();

        /// <summary>
        /// Loads a GGUF model by probing each CandidateDirectories() entry in order.
        /// Logs and throws std::runtime_error if the file is not found in any location.
        /// </summary>
        /// <param name="filename">Filename (not full path) of the GGUF file.</param>
        /// <param name="backend">Backend to use for the llama_model_params.</param>
        void Load(const std::string& filename, Backend backend);

        /// <summary>
        /// Unloads the model and frees all resources.
        /// </summary>
        void Unload() noexcept;

        bool IsLoaded() const noexcept { return m_model != nullptr; }

        llama_model*   Model()   const noexcept { return m_model; }
        llama_context* Context() const noexcept { return m_ctx;   }

    private:
        llama_model*   m_model{ nullptr };
        llama_context* m_ctx{ nullptr };
    };
}
