#pragma once

#include <string>
#include <string_view>

namespace translator {

/**
 * 清洗 MDict HTML 词条正文：移除 script/style、将块级标签转为换行、
 * 去除其余 HTML 标签并解码常见 HTML 实体。
 */
[[nodiscard]] std::string sanitizeHtml(std::string_view html);

} // namespace translator
