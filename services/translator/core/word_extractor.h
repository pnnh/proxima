#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace translator {

/**
 * 从 UTF-8 上下文文本和 Unicode 码点光标偏移中提取英文单词，
 * 或基于词典存在性探测对无空格中文执行覆盖光标位置的最大匹配。
 *
 * 返回 std::nullopt 表示 cursorOffset 越界或输入非法（errorOut 填充原因）。
 */
[[nodiscard]] std::optional<std::string>
extractWordAtCursor(std::string_view utf8Text, int cursorOffset,
                    const std::function<bool(const std::string &)> &hasWordFn,
                    std::string *errorOut = nullptr);

} // namespace translator
