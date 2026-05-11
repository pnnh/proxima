#pragma once
#include <string>

struct llama_model;
struct llama_context;

namespace WorkerAI
{
    // Tokenize prompt, run greedy decoding, return generated text.
    // Caller must ensure model and ctx are valid and loaded.
    std::string DoInference(
        llama_model*       model,
        llama_context*     ctx,
        const std::string& prompt,
        int                maxNewTokens);
}
