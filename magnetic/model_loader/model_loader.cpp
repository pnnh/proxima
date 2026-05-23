#include "model_loader.h"
#include <llama.h>
#include <stdexcept>

// Platform-specific candidate model directories and backend detection.
// Implementations are isolated by #ifdef so the same file compiles on
// both Windows and macOS without separate translation units.

#include <cstdio>
#include <cstdlib>

#if defined(_WIN32)
#  include <shlobj.h>
#  define LOG_INFO(msg) OutputDebugStringA(("[ModelLoader] " + std::string(msg) + "\n").c_str())
#elif defined(__APPLE__)
#  include <dlfcn.h>
#  define LOG_INFO(msg) fprintf(stderr, "[ModelLoader] %s\n", (msg))
#else
#  define LOG_INFO(msg) fprintf(stderr, "[ModelLoader] %s\n", (msg))
#endif

namespace WorkerAI
{
    // -----------------------------------------------------------------------
    // Backend detection
    // -----------------------------------------------------------------------

    Backend DetectBestBackend() noexcept
    {
#if defined(_WIN32)
        if (GetModuleHandleW(L"nvcuda.dll") ||
            LoadLibraryExW(L"nvcuda.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE))
            return Backend::CUDA;
        if (LoadLibraryExW(L"DirectML.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE))
            return Backend::DirectML;
        if (LoadLibraryExW(L"vulkan-1.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE))
            return Backend::Vulkan;
        return Backend::CPU;
#elif defined(__APPLE__)
        // Metal is available on all Apple Silicon and modern Intel Macs.
        // Probe via dlopen to avoid a hard link dependency.
        void* metalLib = dlopen("/System/Library/Frameworks/Metal.framework/Metal",
                                RTLD_LAZY | RTLD_NOLOAD);
        if (metalLib) { dlclose(metalLib); return Backend::Metal; }
        return Backend::CPU;
#else
        return Backend::CPU;
#endif
    }

    const char* BackendName(Backend b) noexcept
    {
        switch (b)
        {
        case Backend::Metal:    return "Metal";
        case Backend::CUDA:     return "CUDA";
        case Backend::DirectML: return "DirectML";
        case Backend::Vulkan:   return "Vulkan";
        default:                return "CPU";
        }
    }

    // -----------------------------------------------------------------------
    // Candidate directories
    // -----------------------------------------------------------------------

    /*static*/ std::vector<std::filesystem::path> ModelLoader::CandidateDirectories()
    {
        std::vector<std::filesystem::path> candidates;

        // Development: ./models relative to working directory.
        candidates.push_back(std::filesystem::current_path() / "models");

#if defined(_WIN32)
        wchar_t* localAppData = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(
                FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &localAppData))
            && localAppData)
        {
            candidates.push_back(
                std::filesystem::path(localAppData) / L"CsWinRTApp" / L"models");
            CoTaskMemFree(localAppData);
        }
        wchar_t* userProfile = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(
                FOLDERID_Profile, KF_FLAG_DEFAULT, nullptr, &userProfile))
            && userProfile)
        {
            candidates.push_back(
                std::filesystem::path(userProfile) / L".cache" / L"models");
            CoTaskMemFree(userProfile);
        }
#elif defined(__APPLE__)
        if (const char* home = getenv("HOME"))
        {
            std::filesystem::path h(home);
            // Priority matches ModelDiscoveryService.swift on the UI side:
            // 1. ~/.cache/models (requires temp-exception entitlement)
            candidates.push_back(h / ".cache" / "models");
            // 2. ~/.local/models (requires temp-exception entitlement)
            candidates.push_back(h / ".local" / "models");
            // 3. ~/Library/Application Support/Kepler/models (container, always accessible)
            std::filesystem::path dir =
                h / "Library" / "Application Support" / "Kepler" / "models";
            std::error_code ec;
            std::filesystem::create_directories(dir, ec);
            candidates.push_back(dir);
        }
#endif
        return candidates;
    }

    // -----------------------------------------------------------------------
    // ModelLoader
    // -----------------------------------------------------------------------

    void ModelLoader::Load(const std::string& filename, Backend backend)
    {
        Unload();

        std::filesystem::path modelPath;

        // If the caller supplied an absolute path, use it directly.
        // This handles the case where the UI process resolves the real path
        // and passes it to the sandboxed Worker (whose HOME differs).
        // Use std::filesystem::path::is_absolute() to support both Unix (/path)
        // and Windows (C:\path or \\server\path) absolute path formats.
        if (!filename.empty() && std::filesystem::path(filename).is_absolute())
        {
            std::filesystem::path abs(filename);
            if (std::filesystem::exists(abs))
                modelPath = abs;
            else
                throw std::runtime_error("Model file not found at path: " + filename);
        }
        else
        {
            const auto candidates = CandidateDirectories();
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
                std::string tried;
                for (const auto& dir : candidates)
                    tried += "\n  " + (dir / filename).string();
                throw std::runtime_error("Model file not found. Tried:" + tried);
            }
        }

        llama_backend_init();

        llama_model_params mparams = llama_model_default_params();
        switch (backend)
        {
        case Backend::Metal:
        case Backend::CUDA:
        case Backend::DirectML:
        case Backend::Vulkan:
            mparams.n_gpu_layers = 99;
            break;
        default:
            mparams.n_gpu_layers = 0;
            break;
        }

        m_model = llama_model_load_from_file(modelPath.string().c_str(), mparams);
        if (!m_model)
            throw std::runtime_error("llama_model_load_from_file failed: " + filename);

        llama_context_params cparams = llama_context_default_params();
        cparams.n_ctx   = 2048;
        cparams.n_batch = 512;

        m_ctx = llama_init_from_model(m_model, cparams);
        if (!m_ctx)
        {
            llama_model_free(m_model);
            m_model = nullptr;
            throw std::runtime_error("llama_init_from_model failed.");
        }
    }

    void ModelLoader::Unload() noexcept
    {
        if (m_ctx)   { llama_free(m_ctx);         m_ctx   = nullptr; }
        if (m_model) { llama_model_free(m_model);  m_model = nullptr; }
    }

    ModelLoader::~ModelLoader()
    {
        Unload();
        llama_backend_free();
    }
}
