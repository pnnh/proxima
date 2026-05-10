#pragma once

#include "model_loader.h"
#include <string>
#include <vector>
#include <cstdint>

// Forward declarations (avoids pulling llama.h into every TU).
struct llama_model;
struct llama_context;

namespace WorkerAI
{
    // -----------------------------------------------------------------------
    // Raw inference helper — exposed for direct use by the generate handler.
    // Tokenizes the prompt, runs greedy decoding, returns generated text.
    // -----------------------------------------------------------------------
    std::string DoInference(
        llama_model* model,
        llama_context* ctx,
        const std::string& prompt,
        int maxNewTokens);

    // -----------------------------------------------------------------------
    // TextAnalyzer
    //
    // Uses a loaded llama_context to extract tags and a one-sentence summary
    // from a text file.
    // -----------------------------------------------------------------------
    struct TextAnalysisResult
    {
        std::vector<std::string> tags;
        std::string              summary;
        std::string              language;  // e.g. "zh", "en", "ja" (best-effort)
    };

    class TextAnalyzer
    {
    public:
        explicit TextAnalyzer(ModelLoader& loader) noexcept : m_loader(loader) {}

        /// <summary>
        /// Analyzes the given text and returns tags + summary.
        /// The text is truncated to fit the context window.
        /// </summary>
        /// <param name="content">Raw text content.</param>
        TextAnalysisResult Analyze(const std::string& content);

    private:
        std::string RunInference(const std::string& prompt, int maxNewTokens = 256);
        static std::string TruncateToTokenBudget(const std::string& text, int maxChars);
        static std::vector<std::string> ParseTagLine(const std::string& line);
        static std::string DetectLanguageHeuristic(const std::string& text);

        ModelLoader& m_loader;
    };

    // -----------------------------------------------------------------------
    // ImageAnalyzer
    //
    // Uses Windows.Media.Ocr to extract text from images, then feeds that
    // text through a llama_context to generate tags and a description.
    // For images with no extractable text, returns metadata-based tags.
    // -----------------------------------------------------------------------
    struct ImageAnalysisResult
    {
        std::vector<std::string> tags;
        std::string              description;
        double                   confidence;   // 0.0 – 1.0
    };

    class ImageAnalyzer
    {
    public:
        explicit ImageAnalyzer(ModelLoader& loader) noexcept : m_loader(loader) {}

        /// <summary>
        /// Analyzes the image at filePath.
        /// Uses OCR → llama pipeline when text is present;
        /// falls back to file-metadata tags otherwise.
        /// </summary>
        ImageAnalysisResult Analyze(const std::wstring& filePath);

    private:
        // Extracts OCR text from the image using Windows.Media.Ocr (COM/WinRT).
        static std::string OcrExtract(const std::wstring& filePath);
        // Derives basic tags from image metadata (extension, size, dimensions).
        static ImageAnalysisResult MetadataFallback(const std::wstring& filePath);

        ModelLoader& m_loader;
    };
}
