#include "dict/mdx/ripemd128.h"

#include <cstring>
#include <vector>

namespace translator {
namespace {

inline uint32_t rol(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }

inline uint32_t f(int j, uint32_t x, uint32_t y, uint32_t z) {
  if (j < 16)
    return x ^ y ^ z;
  if (j < 32)
    return (x & y) | (~x & z);
  if (j < 48)
    return (x | ~y) ^ z;
  return (x & z) | (y & ~z);
}

inline uint32_t K(int j) {
  if (j < 16)
    return 0x00000000U;
  if (j < 32)
    return 0x5A827999U;
  if (j < 48)
    return 0x6ED9EBA1U;
  return 0x8F1BBCDCU;
}

inline uint32_t Kp(int j) {
  if (j < 16)
    return 0x50A28BE6U;
  if (j < 32)
    return 0x5C4DD124U;
  if (j < 48)
    return 0x6D703EF3U;
  return 0x00000000U;
}

constexpr int r[64] = {
  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
  7,  4,  13, 1,  10, 6,  15, 3,  12, 0,  9,  5,  2,  14, 11, 8,
  3,  10, 14, 4,  9,  15, 8,  1,  2,  7,  0,  6,  13, 11, 5,  12,
  1,  9,  11, 10, 0,  8,  12, 4,  13, 3,  7,  15, 14, 5,  6,  2};

constexpr int rp[64] = {
  5,  14, 7,  0,  9,  2,  11, 4,  13, 6,  15, 8,  1,  10, 3,  12,
  6,  11, 3,  7,  0,  13, 5,  10, 14, 15, 8,  12, 4,  9,  1,  2,
  15, 5,  1,  3,  7,  14, 6,  9,  11, 8,  12, 2,  10, 0,  4,  13,
  8,  6,  4,  1,  3,  11, 15, 0,  5,  12, 2,  13, 9,  7,  10, 14};

constexpr int s[64] = {
  11, 14, 15, 12, 5,  8,  7,  9,  11, 13, 14, 15, 6,  7,  9,  8,
  7,  6,  8,  13, 11, 9,  7,  15, 7,  12, 15, 9,  11, 7,  13, 12,
  11, 13, 6,  7,  14, 9,  13, 15, 14, 8,  13, 6,  5,  12, 7,  5,
  11, 12, 14, 15, 14, 15, 9,  8,  9,  14, 5,  6,  8,  6,  5,  12};

constexpr int sp[64] = {
  8,  9,  9,  11, 13, 15, 15, 5,  7,  7,  8,  11, 14, 14, 12, 6,
  9,  13, 15, 7,  12, 8,  9,  11, 7,  7,  12, 7,  6,  15, 13, 11,
  9,  7,  15, 11, 8,  6,  6,  14, 12, 13, 5,  14, 13, 13, 7,  5,
  15, 5,  8,  11, 14, 14, 6,  14, 6,  9,  12, 9,  12, 5,  15, 8};

} // namespace

std::array<uint8_t, 16> ripemd128(const uint8_t *data, size_t len) {
  std::vector<uint8_t> msg(data, data + len);
  msg.push_back(0x80);
  while ((msg.size() % 64) != 56) {
    msg.push_back(0x00);
  }
  const uint64_t bitLen = static_cast<uint64_t>(len) * 8ULL;
  for (int i = 0; i < 8; ++i) {
    msg.push_back(static_cast<uint8_t>((bitLen >> (8 * i)) & 0xFF));
  }

  uint32_t h0 = 0x67452301U;
  uint32_t h1 = 0xEFCDAB89U;
  uint32_t h2 = 0x98BADCFEU;
  uint32_t h3 = 0x10325476U;

  for (size_t offset = 0; offset < msg.size(); offset += 64) {
    uint32_t X[16];
    for (int i = 0; i < 16; ++i) {
      const size_t idx = offset + static_cast<size_t>(i) * 4;
      X[i] = static_cast<uint32_t>(msg[idx]) |
             (static_cast<uint32_t>(msg[idx + 1]) << 8) |
             (static_cast<uint32_t>(msg[idx + 2]) << 16) |
             (static_cast<uint32_t>(msg[idx + 3]) << 24);
    }

    uint32_t al = h0, bl = h1, cl = h2, dl = h3;
    uint32_t ar = h0, br = h1, cr = h2, dr = h3;

    for (int j = 0; j < 64; ++j) {
      const uint32_t tl =
        rol(al + f(j, bl, cl, dl) + X[r[j]] + K(j), s[j]);
      al = dl;
      dl = cl;
      cl = bl;
      bl = tl;

      const uint32_t tr =
        rol(ar + f(63 - j, br, cr, dr) + X[rp[j]] + Kp(j), sp[j]);
      ar = dr;
      dr = cr;
      cr = br;
      br = tr;
    }

    const uint32_t t = h1 + cl + dr;
    h1 = h2 + dl + ar;
    h2 = h3 + al + br;
    h3 = h0 + bl + cr;
    h0 = t;
  }

  std::array<uint8_t, 16> out{};
  const uint32_t hs[4] = {h0, h1, h2, h3};
  for (int i = 0; i < 4; ++i) {
    out[i * 4 + 0] = static_cast<uint8_t>(hs[i] & 0xFF);
    out[i * 4 + 1] = static_cast<uint8_t>((hs[i] >> 8) & 0xFF);
    out[i * 4 + 2] = static_cast<uint8_t>((hs[i] >> 16) & 0xFF);
    out[i * 4 + 3] = static_cast<uint8_t>((hs[i] >> 24) & 0xFF);
  }
  return out;
}

} // namespace translator
