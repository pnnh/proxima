#pragma once
#include <filesystem>
#include <string>
#include <vector>

// Forward-declare llama types to avoid pulling in llama.h in headers.
struct llama_model;
struct llama_context;

namespace WorkerAI
{
    enum class Backend { CPU, Metal, CUDA, DirectML, Vulkan };

    Backend     DetectBestBackend() noexcept;
    const char* BackendName(Backend b) noexcept;

    class ModelLoader
    {
    public:
        ModelLoader() = default;
        ~ModelLoader();

        ModelLoader(const ModelLoader&)            = delete;
        ModelLoader& operator=(const ModelLoader&) = delete;

        void Load(const std::string& filename, Backend backend);
        void Unload() noexcept;

        bool             IsLoaded()  const noexcept { return m_model != nullptr; }
        llama_model*     Model()     const noexcept { return m_model; }
        llama_context*   Context()   const noexcept { return m_ctx; }

        static std::vector<std::filesystem::path> CandidateDirectories();

    private:
        llama_model*   m_model = nullptr;
        llama_context* m_ctx   = nullptr;
    };
}
