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

    // Returns all candidate model directories in probe order:
    //   1. ./models           — development working directory
    //   2. %LOCALAPPDATA%\CsWinRTApp\models  — installed / production
    //   3. ~/.cache/models    — shared user cache (HuggingFace-style layout)
    /*static*/ std::vector<std::filesystem::path> ModelLoader::CandidateDirectories()
    {
        std::vector<std::filesystem::path> candidates;

        // 1. Development: ./models relative to the current working directory.
        candidates.push_back(std::filesystem::current_path() / L"models");

        // 2. Production: %LOCALAPPDATA%\CsWinRTApp\models
        wchar_t* localAppData = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(
                FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &localAppData))
            && localAppData)
        {
            std::filesystem::path appDataDir =
                std::filesystem::path(localAppData) / L"CsWinRTApp" / L"models";
            CoTaskMemFree(localAppData);
            std::error_code ec;
            std::filesystem::create_directories(appDataDir, ec);
            candidates.push_back(std::move(appDataDir));
        }

        // 3. User cache: %USERPROFILE%\.cache\models  (~/.cache/models)
        wchar_t* userProfile = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(
                FOLDERID_Profile, KF_FLAG_DEFAULT, nullptr, &userProfile))
            && userProfile)
        {
            candidates.push_back(
                std::filesystem::path(userProfile) / L".cache" / L"models");
            CoTaskMemFree(userProfile);
        }

        return candidates;
    }

    void ModelLoader::Load(const std::string& filename, Backend backend)
    {
        Unload();

        // Probe each candidate directory in order and use the first hit.
        const auto candidates = CandidateDirectories();
        std::filesystem::path modelPath;
        for (const auto& dir : candidates)
        {
            const auto candidate = dir / filename;
            if (std::filesystem::exists(candidate))
            {
                modelPath = candidate;
                break;
            }
        }

        if (modelPath.empty())
        {
            // Build a human-readable list of all paths that were tried.
            std::string tried;
            for (const auto& dir : candidates)
            {
                tried += "\n  " + (dir / filename).string();
            }
            const std::string msg = "Model file not found. Tried:" + tried;
            OutputDebugStringA(("[ModelLoader] " + msg + "\n").c_str());
            throw std::runtime_error(msg);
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
