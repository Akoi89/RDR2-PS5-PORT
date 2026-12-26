// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// The game's own artwork behind the launcher. The payload makes the file out of the copy that is
// installed (src/pictures.h); until it has, and without it, art.hpp's painting is there.
#pragma once

#include <cstring>

#include "art.hpp"
#include "raster.hpp"

namespace port {

class Pictures {
 public:
  Pictures(int w, int h) : w_(w), h_(h) {}
  const Texture *art() const { return &art_; }
  const Texture *calm() const { return &calm_; }
  const Texture *name() const { return name_px_.empty() ? nullptr : &name_; }

  void paint() { use(Art::paint(w_, h_)); }

  // A file that is anything else changes nothing.
  bool read(const std::vector<unsigned char>& file) {
    int32_t size[4];
    if (file.size() < 20 || std::memcmp(file.data(), "PIC1", 4)) return false;
    std::memcpy(size, file.data() + 4, 16);
    const size_t n = size_t(w_) * size_t(h_);
    if (size[0] != w_ || size[1] != h_ || size[2] < 1 || size[2] > w_ || size[3] < 1 || size[3] > h_) return false;
    const size_t m = size_t(size[2]) * size_t(size[3]);
    if (file.size() != 20 + n * 3 + m * 4) return false;
    const unsigned char* from = file.data() + 20;
    std::vector<uint32_t> px(n);
    for (size_t i = 0; i < n; i++, from += 3) px[i] = 0xff000000u | uint32_t(from[2]) << 16 | uint32_t(from[1]) << 8 | from[0];
    name_px_.resize(m);
    std::memcpy(name_px_.data(), from, m * 4);
    name_ = {size[2], size[3], name_px_.data(), false};
    use(std::move(px));
    Art::shade_edges(art_px_, w_, h_);
    return true;
  }

 private:
  void use(std::vector<uint32_t> px) {
    calm_px_ = Art::calm(px), art_px_ = std::move(px);
    Art::shade_left(art_px_, w_);
    art_ = {w_, h_, art_px_.data(), true}, calm_ = {w_, h_, calm_px_.data(), true};
  }
  int w_, h_;
  std::vector<uint32_t> art_px_, calm_px_, name_px_;
  Texture art_, calm_, name_;
};

}  // namespace port
