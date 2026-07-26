#pragma once
#include <filesystem>
#include <string>

struct llama_model;
struct llama_context;

namespace WorkerAI
{
    // Text inference: tokenize prompt, greedy decode, return generated text.
    std::string DoInference(
        llama_model*       model,
        llama_context*     ctx,
        const std::string& prompt,
        int                maxNewTokens);

    // LLaVA image analysis: load image at path, run multimodal inference.
    // clip_model_path: path to a LLaVA clip vision encoder model (.gguf or .bin).
    // Returns descriptive text from the vision model.
    std::string AnalyzeImageLLaVA(
        llama_model*                    model,
        llama_context*                  ctx,
        const std::filesystem::path&    imagePath,
        const std::string&              prompt,
        const std::string&              clipModelPath,
        int                             maxNewTokens = 512);
}
