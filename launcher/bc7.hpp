// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// The PS5 wants its home screen pictures as BC7. This writes its mode 6 only: one line of 16 colours
// for each 4x4 pixels, which suits a painting.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace port::bc7 {

constexpr int kWeight[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};

// 16 opaque pixels to 16 bytes
inline void block(const uint32_t px[16], uint8_t out[16]) {
  float c[16][3], mid[3] = {}, axis[3] = {1, 1, 1};
  for (int i = 0; i < 16; i++)
    for (int k = 0; k < 3; k++) c[i][k] = float(px[i] >> 8 * k & 255), mid[k] += c[i][k] / 16;
  // the direction the colours spread in most
  float spread[3][3] = {};
  for (const auto& p : c)
    for (int a = 0; a < 3; a++)
      for (int b = 0; b < 3; b++) spread[a][b] += (p[a] - mid[a]) * (p[b] - mid[b]);
  for (int round = 0; round < 8; round++) {
    float next[3] = {}, most = 0;
    for (int a = 0; a < 3; a++) {
      for (int b = 0; b < 3; b++) next[a] += spread[a][b] * axis[b];
      most = std::max(most, std::fabs(next[a]));
    }
    if (most < 1e-6f) break;
    for (int a = 0; a < 3; a++) axis[a] = next[a] / most;
  }
  const float size = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];
  float lo = 0, hi = 0;
  for (const auto& p : c) {
    const float t = ((p[0] - mid[0]) * axis[0] + (p[1] - mid[1]) * axis[1] + (p[2] - mid[2]) * axis[2]) / size;
    lo = std::min(lo, t), hi = std::max(hi, t);
  }
  // both ends in 7 bits, and an eighth that is always 1: that keeps alpha at 255
  int end[2][3], index[16];
  for (int k = 0; k < 3; k++)
    for (int e = 0; e < 2; e++)
      end[e][k] = std::clamp(int(std::lround((mid[k] + axis[k] * (e ? hi : lo) - 1) / 2)), 0, 127);
  for (int i = 0; i < 16; i++) {
    int best = 1 << 30;
    for (int w = 0; w < 16; w++) {
      int off = 0;
      for (int k = 0; k < 3; k++) {
        const int v = ((64 - kWeight[w]) * (end[0][k] * 2 + 1) + kWeight[w] * (end[1][k] * 2 + 1) + 32) >> 6;
        off += (v - int(c[i][k])) * (v - int(c[i][k]));
      }
      if (off < best) best = off, index[i] = w;
    }
  }
  if (index[0] > 7) {  // the first index has no room for its top bit
    for (int k = 0; k < 3; k++) std::swap(end[0][k], end[1][k]);
    for (int& w : index) w = 15 - w;
  }
  std::memset(out, 0, 16);
  int at = 0;
  const auto put = [&](int v, int bits) {
    for (int i = 0; i < bits; i++, at++) out[at / 8] = uint8_t(out[at / 8] | (v >> i & 1) << at % 8);
  };
  put(64, 7);
  for (int k = 0; k < 3; k++) put(end[0][k], 7), put(end[1][k], 7);
  put(127, 7), put(127, 7), put(1, 1), put(1, 1);
  for (int i = 0; i < 16; i++) put(index[i], i ? 4 : 3);
}

// A whole picture as a .dds file; its sides are multiples of 4.
inline std::string dds(const std::vector<uint32_t>& px, int w, int h) {
  uint32_t head[37] = {0x20534444, 124, 0xa1007, uint32_t(h), uint32_t(w), uint32_t(w * h), 0, 1};
  head[19] = 32, head[20] = 4, head[21] = 0x30315844;  // "DX10"
  head[27] = 0x1000;
  head[32] = 98, head[33] = 3, head[35] = 1;
  std::string out(reinterpret_cast<const char*>(head), sizeof(head));
  for (int y = 0; y < h; y += 4)
    for (int x = 0; x < w; x += 4) {
      uint32_t p[16];
      uint8_t b[16];
      for (int i = 0; i < 16; i++) p[i] = px[size_t(y + i / 4) * size_t(w) + size_t(x + i % 4)];
      block(p, b);
      out.append(reinterpret_cast<const char*>(b), sizeof(b));
    }
  return out;
}

}  // namespace port::bc7
