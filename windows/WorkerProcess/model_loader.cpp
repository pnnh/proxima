#include "pch.h"
#include "model_loader.h"

// llama.cpp public header — provided by vcpkg llama-cpp.
// If the package is not yet installed, this file will not exist and the
// build will fail with a clear "file not found" error rather than silently
// compiling a no-op implementation.
#include <llama.h>

#include <shlobj.h>     // SHGetKnownFolderPath / FOLDERID_LocalAppData

namespace WorkerAI
{
    // -----------------------------------------------------------------------
    // Backend detection
    // -----------------------------------------------------------------------

    Backend DetectBestBackend() noexcept
    {
        // CUDA: look for nvcuda.dll which is present on any NVIDIA GPU system.
        if (GetModuleHandleW(L"nvcuda.dll") ||
            LoadLibraryExW(L"nvcuda.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE))
        {
            return Backend::CUDA;
        }

        // DirectML: Windows.AI.MachineLearning is present on Windows 10 1903+
        // with DirectML support.  We probe the DLL rather than the WinRT type
        // system to avoid a hard dependency at link time.
        if (LoadLibraryExW(L"DirectML.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE))
        {
            return Backend::DirectML;
        }

        // Vulkan: vulkan-1.dll is present when any Vulkan-capable GPU is installed.
        if (LoadLibraryExW(L"vulkan-1.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE))
        {
            return Backend::Vulkan;
        }

        return Backend::CPU;
    }

    const char* BackendName(Backend b) noexcept
    {
        switch (b)
        {
        case Backend::CUDA:    return "CUDA";
        case Backend::DirectML: return "DirectML";
        case Backend::Vulkan:  return "Vulkan";
        default:               return "CPU";
        }
    }

    // -----------------------------------------------------------------------
    // ModelLoader
    // -----------------------------------------------------------------------

    /*static*/ std::filesystem::path ModelLoader::ModelsDirectory()
    {
        // Resolve %LOCALAPPDATA%\CsWinRTApp\models
        wchar_t* localAppData = nullptr;
        const HRESULT hr = SHGetKnownFolderPath(
            FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &localAppData);

        if (FAILED(hr) || !localAppData)
        {
            throw std::runtime_error("Cannot determine LocalAppData path.");
        }

        std::filesystem::path dir = std::filesystem::path(localAppData) / L"CsWinRTApp" / L"models";
        CoTaskMemFree(localAppData);

        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        // Ignore ec — if the directory cannot be created Load() will fail below.

        return dir;
    }

    void ModelLoader::Load(const std::string& filename, Backend backend)
    {
        Unload();

        const std::filesystem::path modelPath = ModelsDirectory() / filename;
        if (!std::filesystem::exists(modelPath))
        {
            throw std::runtime_error(
                "Model file not found: " + modelPath.string());
        }

        llama_backend_init();

        llama_model_params mparams = llama_model_default_params();

        // Map backend to llama GPU selection.
        switch (backend)
        {
        case Backend::CUDA:
        case Backend::Vulkan:
            // Offload as many layers as possible to GPU.
            mparams.n_gpu_layers = 99;
            break;
        case Backend::DirectML:
            // DirectML uses a different API path in llama.cpp; offload
            // layers the same way — the backend will honour its own limits.
            mparams.n_gpu_layers = 99;
            break;
        default:
            mparams.n_gpu_layers = 0;
            break;
        }

        m_model = llama_model_load_from_file(modelPath.string().c_str(), mparams);
        if (!m_model)
        {
            throw std::runtime_error("llama_model_load_from_file failed for: " + filename);
        }

        llama_context_params cparams = llama_context_default_params();
        cparams.n_ctx    = 2048;   // context window
        cparams.n_batch  = 512;    // logical batch size

        m_ctx = llama_new_context_with_model(m_model, cparams);
        if (!m_ctx)
        {
            llama_model_free(m_model);
            m_model = nullptr;
            throw std::runtime_error("llama_new_context_with_model failed.");
        }
    }

    void ModelLoader::Unload() noexcept
    {
        if (m_ctx)
        {
            llama_free(m_ctx);
            m_ctx = nullptr;
        }
        if (m_model)
        {
            llama_model_free(m_model);
            m_model = nullptr;
        }
    }

    ModelLoader::~ModelLoader()
    {
        Unload();
        llama_backend_free();
    }
}
