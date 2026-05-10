#include "pch.h"
#include "analysis_engine.h"

// llama.cpp
#include <llama.h>
#include <llama-cpp.h>

// Windows.Media.Ocr (WinRT)
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Graphics.Imaging.h>

#include <sstream>
#include <algorithm>
#include <charconv>
#include <filesystem>

namespace WorkerAI
{
    // -----------------------------------------------------------------------
    // Internal helpers
    // -----------------------------------------------------------------------

    // Tokenize and decode a single inference run.
    std::string DoInference(
        llama_model* model,
        llama_context* ctx,
        const std::string& prompt,
        int maxNewTokens)
    {
        // Tokenize the prompt.
        const int nPromptTokens = -llama_tokenize(llama_model_get_vocab(model), prompt.c_str(), static_cast<int>(prompt.size()),
            nullptr, 0, /*add_special=*/true, /*parse_special=*/false);

        std::vector<llama_token> tokens(nPromptTokens);
        llama_tokenize(llama_model_get_vocab(model), prompt.c_str(), static_cast<int>(prompt.size()),
                       tokens.data(), nPromptTokens,
                       /*add_special=*/true, /*parse_special=*/false);

        // Feed prompt.
        llama_memory_clear(llama_get_memory(ctx), true);

        llama_batch batch = llama_batch_get_one(tokens.data(), static_cast<int>(tokens.size()));
        if (llama_decode(ctx, batch) != 0)
        {
            return {};
        }

        // Build a greedy sampler.
        llama_sampler_ptr sampler{
            llama_sampler_chain_init(llama_sampler_chain_default_params()) };
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_temp(0.1f));
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_greedy());

        // Decode tokens one by one until EOS or limit.
        std::string output;
        const llama_token eosToken = llama_vocab_eos(llama_model_get_vocab(model));

        for (int i = 0; i < maxNewTokens; ++i)
        {
            const llama_token newToken = llama_sampler_sample(sampler.get(), ctx, -1);
            if (newToken == eosToken)
            {
                break;
            }

            char buf[256]{};
            const int len = llama_token_to_piece(
                llama_model_get_vocab(model), newToken, buf, sizeof(buf) - 1,
                /*lstrip=*/0, /*special=*/false);
            if (len > 0)
            {
                output.append(buf, static_cast<size_t>(len));
            }

            llama_token singleToken = newToken;
            llama_batch nextBatch = llama_batch_get_one(&singleToken, 1);
            llama_decode(ctx, nextBatch);
        }

        return output;
    }

    // -----------------------------------------------------------------------
    // TextAnalyzer
    // -----------------------------------------------------------------------

    /*static*/ std::string TextAnalyzer::TruncateToTokenBudget(
        const std::string& text, int maxChars)
    {
        if (static_cast<int>(text.size()) <= maxChars)
        {
            return text;
        }
        // Truncate at a UTF-8-safe boundary (find last space).
        std::string truncated = text.substr(0, static_cast<size_t>(maxChars));
        const size_t lastSpace = truncated.rfind(' ');
        if (lastSpace != std::string::npos)
        {
            truncated.resize(lastSpace);
        }
        truncated += "\n...[truncated]";
        return truncated;
    }

    /*static*/ std::vector<std::string> TextAnalyzer::ParseTagLine(
        const std::string& line)
    {
        std::vector<std::string> tags;
        std::istringstream ss(line);
        std::string token;
        while (std::getline(ss, token, ','))
        {
            // Trim whitespace.
            const auto start = token.find_first_not_of(" \t\r\n");
            const auto end   = token.find_last_not_of(" \t\r\n");
            if (start != std::string::npos)
            {
                tags.push_back(token.substr(start, end - start + 1));
            }
        }
        return tags;
    }

    /*static*/ std::string TextAnalyzer::DetectLanguageHeuristic(
        const std::string& text)
    {
        // Very rough heuristic: count non-ASCII bytes.
        size_t nonAscii = 0;
        for (const unsigned char c : text)
        {
            if (c > 127) ++nonAscii;
        }
        // If >10% non-ASCII, guess CJK; otherwise English.
        return (nonAscii * 10 > text.size()) ? "zh" : "en";
    }

    TextAnalysisResult TextAnalyzer::Analyze(const std::string& content)
    {
        if (!m_loader.IsLoaded())
        {
            throw std::runtime_error("Text model not loaded.");
        }

        // Limit input to roughly 1500 chars to leave room for the prompt
        // and output within a 2048-token context window.
        const std::string snippet = TruncateToTokenBudget(content, 1500);
        const std::string lang    = DetectLanguageHeuristic(snippet);

        // ---- Tag extraction ----
        const std::string tagPrompt =
            "Extract 5 to 10 comma-separated keyword tags from the following text. "
            "Output only the tags, nothing else.\n\n"
            "Text:\n" + snippet + "\n\nTags:";

        const std::string tagLine = DoInference(
            m_loader.Model(), m_loader.Context(), tagPrompt, 128);

        // ---- Summary ----
        const std::string summaryPrompt =
            "Summarize the following text in one sentence.\n\n"
            "Text:\n" + snippet + "\n\nSummary:";

        const std::string summary = DoInference(
            m_loader.Model(), m_loader.Context(), summaryPrompt, 128);

        TextAnalysisResult result;
        result.tags     = ParseTagLine(tagLine);
        result.summary  = summary;
        result.language = lang;
        return result;
    }

    // -----------------------------------------------------------------------
    // ImageAnalyzer — OCR path
    // -----------------------------------------------------------------------

    /*static*/ std::string ImageAnalyzer::OcrExtract(const std::wstring& filePath)
    {
        try
        {
            // Load the image file via WinRT StorageFile.
            auto storageFile = winrt::Windows::Storage::StorageFile::GetFileFromPathAsync(
                winrt::hstring{ filePath }).get();

            auto stream = storageFile.OpenAsync(
                winrt::Windows::Storage::FileAccessMode::Read).get();

            // Decode the image into a SoftwareBitmap.
            auto decoder = winrt::Windows::Graphics::Imaging::BitmapDecoder::CreateAsync(
                stream).get();

            auto bitmap = decoder.GetSoftwareBitmapAsync().get();

            // Convert to BGRA8 (required by OcrEngine).
            auto converted = winrt::Windows::Graphics::Imaging::SoftwareBitmap::Convert(
                bitmap,
                winrt::Windows::Graphics::Imaging::BitmapPixelFormat::Bgra8,
                winrt::Windows::Graphics::Imaging::BitmapAlphaMode::Premultiplied);

            // Run OCR with the default language.
            auto ocrEngine = winrt::Windows::Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
            if (!ocrEngine)
            {
                return {};
            }

            auto result = ocrEngine.RecognizeAsync(converted).get();

            // Collect all recognized text.
            std::string text;
            for (const auto& line : result.Lines())
            {
                text += winrt::to_string(line.Text()) + " ";
            }
            return text;
        }
        catch (...)
        {
            // OCR failure is non-fatal; caller will use metadata fallback.
            return {};
        }
    }

    /*static*/ ImageAnalysisResult ImageAnalyzer::MetadataFallback(
        const std::wstring& filePath)
    {
        namespace fs = std::filesystem;

        ImageAnalysisResult result;
        result.confidence = 0.3;

        const fs::path p{ filePath };
        const std::string ext = p.extension().string();
        const std::string stem = p.stem().string();

        // Extension-based tags.
        if (ext == ".jpg" || ext == ".jpeg") result.tags.push_back("jpeg");
        else if (ext == ".png")              result.tags.push_back("png");
        else if (ext == ".gif")              result.tags.push_back("gif");
        else if (ext == ".webp")             result.tags.push_back("webp");
        else if (ext == ".bmp")              result.tags.push_back("bitmap");
        result.tags.push_back("image");

        // File size category.
        std::error_code ec;
        const uintmax_t bytes = fs::file_size(p, ec);
        if (!ec)
        {
            if (bytes < 100 * 1024)         result.tags.push_back("small");
            else if (bytes < 2 * 1024 * 1024) result.tags.push_back("medium");
            else                            result.tags.push_back("large");
        }

        result.description = "Image file: " + stem + ext;
        return result;
    }

    ImageAnalysisResult ImageAnalyzer::Analyze(const std::wstring& filePath)
    {
        // Step 1: attempt OCR.
        const std::string ocrText = OcrExtract(filePath);

        if (!ocrText.empty() && m_loader.IsLoaded())
        {
            // Step 2a: OCR succeeded — run llama.cpp on the extracted text.
            TextAnalyzer textAnalyzer(m_loader);
            const TextAnalysisResult textResult = textAnalyzer.Analyze(ocrText);

            ImageAnalysisResult result;
            result.tags        = textResult.tags;
            result.tags.push_back("image");
            result.tags.push_back("ocr");
            result.description = textResult.summary.empty()
                                     ? "Image containing text"
                                     : textResult.summary;
            result.confidence  = 0.75;
            return result;
        }

        // Step 2b: No OCR text (or model not loaded) — metadata fallback.
        return MetadataFallback(filePath);
    }
}
