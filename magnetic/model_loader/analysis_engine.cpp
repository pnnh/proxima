#include "analysis_engine.h"
#include "llava.h"
#include "clip.h"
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

    std::string AnalyzeImageLLaVA(
        llama_model*                    model,
        llama_context*                  ctx,
        const std::filesystem::path&    imagePath,
        const std::string&              prompt,
        const std::string&              clipModelPath,
        int                             maxNewTokens)
    {
        auto* clipCtx = clip_model_load(clipModelPath.c_str(), 0);
        if (!clipCtx)
            return "[error: failed to load clip model from " + clipModelPath + "]";

        llava_image_embed* embed = llava_image_embed_make_with_filename(
            clipCtx, 4, imagePath.string().c_str());
        if (!embed)
        {
            clip_free(clipCtx);
            return "[error: failed to embed image at " + imagePath.string() + "]";
        }

        const std::string sysPrompt =
            "A chat between a curious user and an assistant. "
            "The assistant gives helpful, concise answers.\n"
            "USER: <image>\n" + prompt + "\nASSISTANT:";

        const auto vocab = llama_model_get_vocab(model);
        llama_memory_clear(llama_get_memory(ctx), true);

        const std::string prefix = sysPrompt.substr(0, sysPrompt.find("<image>"));
        const int nPrefix = -llama_tokenize(vocab, prefix.c_str(),
            static_cast<int>(prefix.size()), nullptr, 0, true, false);
        std::vector<llama_token> prefixTokens(nPrefix);
        llama_tokenize(vocab, prefix.c_str(), static_cast<int>(prefix.size()),
            prefixTokens.data(), nPrefix, true, false);
        llama_batch batchPre = llama_batch_get_one(prefixTokens.data(),
            static_cast<int>(prefixTokens.size()));
        llama_decode(ctx, batchPre);

        llava_eval_image_embed(ctx, embed, 512, nullptr);

        const std::string suffix = sysPrompt.substr(sysPrompt.find("<image>") + 7);
        if (!suffix.empty())
        {
            const int nSuffix = -llama_tokenize(vocab, suffix.c_str(),
                static_cast<int>(suffix.size()), nullptr, 0, false, false);
            std::vector<llama_token> suffixTokens(nSuffix);
            llama_tokenize(vocab, suffix.c_str(), static_cast<int>(suffix.size()),
                suffixTokens.data(), nSuffix, false, false);
            llama_batch batchSuf = llama_batch_get_one(suffixTokens.data(),
                static_cast<int>(suffixTokens.size()));
            llama_decode(ctx, batchSuf);
        }

        llama_sampler_ptr sampler{
            llama_sampler_chain_init(llama_sampler_chain_default_params()) };
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_temp(0.1f));
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_greedy());

        const llama_token eosToken = llama_vocab_eos(vocab);
        std::string result;
        for (int i = 0; i < maxNewTokens; ++i)
        {
            const llama_token tok = llama_sampler_sample(sampler.get(), ctx, -1);
            if (tok == eosToken) break;
            char buf[256]{};
            const int len = llama_token_to_piece(vocab, tok, buf, sizeof(buf) - 1, 0, false);
            if (len > 0) result.append(buf, static_cast<size_t>(len));
            llama_token t = tok;
            llama_batch next = llama_batch_get_one(&t, 1);
            llama_decode(ctx, next);
        }

        llava_image_embed_free(embed);
        clip_free(clipCtx);
        return result;
    }
}
