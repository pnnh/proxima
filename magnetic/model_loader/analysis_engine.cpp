#include "analysis_engine.h"
#include <llama.h>
#include <llama-cpp.h>
#include <string>
#include <vector>

namespace WorkerAI
{
    std::string DoInference(
        llama_model*       model,
        llama_context*     ctx,
        const std::string& prompt,
        int                maxNewTokens)
    {
        const llama_vocab* vocab = llama_model_get_vocab(model);

        // Tokenize the prompt.
        const int nPrompt = -llama_tokenize(vocab, prompt.c_str(),
            static_cast<int>(prompt.size()), nullptr, 0, true, false);

        std::vector<llama_token> tokens(nPrompt);
        llama_tokenize(vocab, prompt.c_str(), static_cast<int>(prompt.size()),
            tokens.data(), nPrompt, true, false);

        llama_memory_clear(llama_get_memory(ctx), true);

        llama_batch batch = llama_batch_get_one(tokens.data(),
            static_cast<int>(tokens.size()));
        if (llama_decode(ctx, batch) != 0)
            return {};

        // Greedy sampler.
        llama_sampler_ptr sampler{
            llama_sampler_chain_init(llama_sampler_chain_default_params()) };
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_temp(0.1f));
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_greedy());

        const llama_token eosToken = llama_vocab_eos(vocab);
        std::string output;

        for (int i = 0; i < maxNewTokens; ++i)
        {
            const llama_token tok = llama_sampler_sample(sampler.get(), ctx, -1);
            if (tok == eosToken) break;

            char buf[256]{};
            const int len = llama_token_to_piece(vocab, tok, buf,
                sizeof(buf) - 1, 0, false);
            if (len > 0)
                output.append(buf, static_cast<size_t>(len));

            llama_token t = tok;
            llama_batch next = llama_batch_get_one(&t, 1);
            llama_decode(ctx, next);
        }

        return output;
    }
}
