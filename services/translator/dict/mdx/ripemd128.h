#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace translator {

/**
 * 标准 RIPEMD-128 摘要算法，用于 MDict v2.0 索引块解密。
 */
[[nodiscard]] std::array<uint8_t, 16> ripemd128(const uint8_t *data,
                                                size_t len);

} // namespace translator
