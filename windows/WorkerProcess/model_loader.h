#pragma once

#include <windows.h>
#include <string>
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
    // Model files are expected at:
    //   %LOCALAPPDATA%\CsWinRTApp\models\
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
        /// Returns the models directory path, creating it if necessary.
        /// </summary>
        static std::filesystem::path ModelsDirectory();

        /// <summary>
        /// Loads a GGUF model from <c>ModelsDirectory() / filename</c>.
        /// Throws std::runtime_error if the file does not exist or load fails.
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
