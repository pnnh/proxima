#pragma once

#include "core/types.h"

#include <string>

namespace translator {

/**
 * 整句/段落翻译后端抽象接口（预留后续接入 services/magnetic 等模型服务）。
 */
class ITranslationProvider {
public:
  virtual ~ITranslationProvider() = default;

  [[nodiscard]] virtual std::string name() const = 0;
  [[nodiscard]] virtual bool isAvailable() const = 0;
  [[nodiscard]] virtual TranslateResponse
  translate(const TranslateRequest &req) const = 0;
};

/**
 * 首版默认占位实现：无可用整句翻译模型时返回结构化未配置状态。
 */
class NullTranslationProvider : public ITranslationProvider {
public:
  [[nodiscard]] std::string name() const override { return "none"; }
  [[nodiscard]] bool isAvailable() const override { return false; }

  [[nodiscard]] TranslateResponse
  translate(const TranslateRequest & /*req*/) const override {
    TranslateResponse resp;
    resp.status = "provider_unavailable";
    resp.provider = "none";
    resp.translatedText = "";
    resp.message = "暂未配置整句翻译后端（预留后续接入 magnetic 服务）";
    return resp;
  }
};

} // namespace translator
