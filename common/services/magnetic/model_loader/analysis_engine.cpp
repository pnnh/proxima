#include "analysis_engine.h"
#include <mtmd.h>
#include <mtmd-helper.h>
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

        // Apply the model's built-in chat template so instruction-tuned models
        // receive the expected role markers (e.g. <|user|>…<|end|><|assistant|>).
        // Without this, the model treats the input as raw continuation text and
        // generates unrelated content from its pretraining distribution.
        std::string formattedPrompt;
        bool usingTemplate = false;
        const char* tmpl = llama_model_chat_template(model, nullptr);
        if (tmpl) {
            llama_chat_message msg{ "user", prompt.c_str() };
            // First call with buf=nullptr returns the required buffer size.
            const int32_t needed = llama_chat_apply_template(tmpl, &msg, 1, /*add_ass=*/true,
                                                             nullptr, 0);
            if (needed > 0) {
                formattedPrompt.resize(static_cast<size_t>(needed));
                llama_chat_apply_template(tmpl, &msg, 1, /*add_ass=*/true,
                                          formattedPrompt.data(), needed);
                usingTemplate = true;
            }
        }

        const std::string& textToTokenize = usingTemplate ? formattedPrompt : prompt;

        // When using a chat template, special tokens are already embedded as
        // text in formattedPrompt, so set add_special=false, parse_special=true.
        // For raw prompts keep the original behaviour (add_special=true).
        const bool addSpecial   = !usingTemplate;
        const bool parseSpecial =  usingTemplate;

        const int nPrompt = -llama_tokenize(vocab,
            textToTokenize.c_str(), static_cast<int>(textToTokenize.size()),
            nullptr, 0, addSpecial, parseSpecial);

        std::vector<llama_token> tokens(nPrompt);
        llama_tokenize(vocab,
            textToTokenize.c_str(), static_cast<int>(textToTokenize.size()),
            tokens.data(), nPrompt, addSpecial, parseSpecial);

        llama_memory_clear(llama_get_memory(ctx), true);

        llama_batch batch = llama_batch_get_one(tokens.data(),
            static_cast<int>(tokens.size()));
        if (llama_decode(ctx, batch) != 0)
            return {};

        // Greedy sampler.
        llama_sampler_ptr sampler{
            llama_sampler_chain_init(llama_sampler_chain_default_params()) };
        llama_sampler_chain_add(sampler.get(), llama_sampler_init_greedy());

        const llama_token eosToken = llama_vocab_eos(vocab);
        const llama_token eotToken = llama_vocab_eot(vocab); // end-of-turn; may be -1
        std::string output;

        for (int i = 0; i < maxNewTokens; ++i)
        {
            const llama_token tok = llama_sampler_sample(sampler.get(), ctx, -1);
            if (tok == eosToken || tok == eotToken) break;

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
        // Initialize the mtmd context (replaces clip_model_load).
        mtmd_context_params ctxParams = mtmd_context_params_default();
        ctxParams.n_threads = 4;
        mtmd_context* mtmdCtx = mtmd_init_from_file(clipModelPath.c_str(), model, ctxParams);
        if (!mtmdCtx)
            return "[error: failed to load clip model from " + clipModelPath + "]";

        // Load image from file into a bitmap (replaces llava_image_embed_make_with_filename).
        mtmd_bitmap* bitmap = mtmd_helper_bitmap_init_from_file(mtmdCtx, imagePath.string().c_str());
        if (!bitmap)
        {
            mtmd_free(mtmdCtx);
            return "[error: failed to embed image at " + imagePath.string() + "]";
        }

        // Build the prompt using the mtmd media marker (<__media__>) in place of <image>.
        const std::string marker   = mtmd_default_marker();
        const std::string fullPrompt =
            "A chat between a curious user and an assistant. "
            "The assistant gives helpful, concise answers.\n"
            "USER: " + marker + "\n" + prompt + "\nASSISTANT:";

        // Tokenize the text+image into a list of chunks.
        mtmd_input_chunks* chunks     = mtmd_input_chunks_init();
        mtmd_input_text    inputText  = { fullPrompt.c_str(), /*add_special=*/true, /*parse_special=*/false };
        const mtmd_bitmap* bitmaps[]  = { bitmap };
        if (mtmd_tokenize(mtmdCtx, chunks, &inputText, bitmaps, 1) != 0)
        {
            mtmd_input_chunks_free(chunks);
            mtmd_bitmap_free(bitmap);
            mtmd_free(mtmdCtx);
            return "[error: failed to tokenize input]";
        }

        // Eval all chunks (text via llama_decode, image via mtmd_encode + embedding injection).
        llama_memory_clear(llama_get_memory(ctx), true);
        llama_pos nPast = 0;
        if (mtmd_helper_eval_chunks(mtmdCtx, ctx, chunks, /*n_past=*/0, /*seq_id=*/0,
                                    /*n_batch=*/512, /*logits_last=*/false, &nPast) != 0)
        {
            mtmd_input_chunks_free(chunks);
            mtmd_bitmap_free(bitmap);
            mtmd_free(mtmdCtx);
            return "[error: failed to eval chunks]";
        }

        mtmd_input_chunks_free(chunks);
        mtmd_bitmap_free(bitmap);

        // Greedy decode.
        const llama_vocab* vocab = llama_model_get_vocab(model);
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

        mtmd_free(mtmdCtx);
        return result;
    }
}
