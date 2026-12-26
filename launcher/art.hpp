// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// The picture behind the launcher, on its tile and on its splash screen: a telegraph line across the
// desert at dusk. Painted here, at any size: nothing in it comes from the game.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace port {

class Art {
 public:
  // `horizon`: how far down the land begins; `sun`: how far across it stands
  static std::vector<uint32_t> paint(int w, int h, float horizon = 0.66f, float sun = 0.70f) {
    Art a{w, h, horizon, sun};
    std::vector<uint32_t> px(size_t(w) * size_t(h));
    std::vector<float> ridge[5];
    for (int l = 0; l < 5; l++) {
      ridge[l].resize(size_t(w));
      for (int x = 0; x < w; x++) ridge[l][size_t(x)] = a.land(l, float(x) / float(h));
    }
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) px[size_t(y) * size_t(w) + size_t(x)] = a.pixel(x, y, ridge);
    return px;
  }

  // The same picture for behind text: dark, in one colour, `left` darker still for Home's title.
  static std::vector<uint32_t> calm(const std::vector<uint32_t>& art) {
    std::vector<uint32_t> px(art.size());
    for (size_t i = 0; i < art.size(); i++) {
      const float v = (float(art[i] & 255) * 0.35f + float(art[i] >> 8 & 255) * 0.5f + float(art[i] >> 16 & 255) * 0.15f) / 255;
      px[i] = rgba(mix({0.075f, 0.024f, 0.034f}, {0.27f, 0.080f, 0.062f}, v));
    }
    return px;
  }
  // Darker along the top and the bottom, for the words there.
  static void shade_edges(std::vector<uint32_t>& art, int w, int h) {
    for (size_t i = 0; i < art.size(); i++) {
      const float y = float(i / size_t(w)) / float(h);
      const float t = 0.45f * step(0.20f, 0.02f, y) + 0.80f * step(0.80f, 0.95f, y);
      const Rgb c = {float(art[i] & 255) / 255, float(art[i] >> 8 & 255) / 255, float(art[i] >> 16 & 255) / 255};
      art[i] = rgba(mix(c, {0.05f, 0.015f, 0.02f}, t));
    }
  }
  static void shade_left(std::vector<uint32_t>& art, int w) {
    for (size_t i = 0; i < art.size(); i++) {
      const float t = 0.62f * step(0.60f, 0.05f, float(i % size_t(w)) / float(w));
      const Rgb c = {float(art[i] & 255) / 255, float(art[i] >> 8 & 255) / 255, float(art[i] >> 16 & 255) / 255};
      art[i] = rgba(mix(c, {0.10f, 0.03f, 0.04f}, t));
    }
  }

 private:
  struct Rgb {
    float r, g, b;
  };
  int w, h;
  float horizon, sun;

  Art(int width, int height, float land_from, float sun_at) : w(width), h(height), horizon(land_from), sun(sun_at) {}

  static Rgb mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
  static uint32_t rgba(Rgb c) {
    const auto part = [](float v) { return uint32_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); };
    return 0xff000000 | part(c.b) << 16 | part(c.g) << 8 | part(c.r);
  }
  static float step(float lo, float hi, float v) {
    v = std::clamp((v - lo) / (hi - lo), 0.0f, 1.0f);
    return v * v * (3 - 2 * v);
  }
  static float hash(int x, int y) {
    uint32_t n = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u;
    n = (n ^ n >> 13) * 1274126177u;
    return float((n ^ n >> 16) & 0xffffff) / 16777215.0f;
  }
  static float noise(float x, float y) {
    const int ix = int(std::floor(x)), iy = int(std::floor(y));
    const float fx = step(0, 1, x - float(ix)), fy = step(0, 1, y - float(iy));
    const float a = hash(ix, iy), b = hash(ix + 1, iy), c = hash(ix, iy + 1), d = hash(ix + 1, iy + 1);
    return a + (b - a) * fx + (c - a + (a - b - c + d) * fx) * fy;
  }
  static float rough(float x, float y, int octaves) {
    float v = 0, k = 0.5f;
    for (int i = 0; i < octaves; i++, k /= 2, x *= 2.03f, y *= 2.03f) v += noise(x, y) * k;
    return v;
  }

  // The top of a layer of land, far to near, in picture heights from the top.
  float land(int l, float x) const {
    const float n = rough(x * (1.5f + float(l)) + float(l) * 17.3f, float(l) * 5.1f, 6);
    switch (l) {
      case 0: return horizon - 0.02f - 0.10f * n;
      case 1: {  // buttes: flat tops, steep sides, rubble at the foot
        float top = horizon + 0.02f - 0.03f * n;
        const auto butte = [&](float at, float half, float tall) {
          const float off = std::fabs(x - at * float(w) / float(h)) + 0.012f * (n - 0.5f);
          const float rock = tall * (0.74f * step(half + 0.012f, half, off) + 0.26f * step(half * 2.1f, half, off));
          top = std::min(top, horizon + 0.02f - rock - 0.012f * n * step(half, half * 0.8f, off));
        };
        butte(0.455f, 0.050f, 0.120f), butte(0.515f, 0.018f, 0.090f), butte(0.985f, 0.075f, 0.150f);
        return top;
      }
      case 2: return horizon + 0.07f - 0.08f * n;
      case 3: return horizon + 0.14f - 0.09f * n;
    }
    // the ground we stand on, with grass
    const float blade = std::fabs(std::fmod(x * 190 + 3 * noise(x * 40, 1), 1.0f) - 0.5f) * 2;
    return horizon + 0.235f - 0.05f * n - 0.022f * blade * blade * noise(x * 70, 9.4f);
  }

  // how much of the pixel a pole and its wires cover: they come from far left to near right
  float poles(float x, float y) const {
    x = float(w) / float(h) - x;
    const float one = 1.0f / float(h);
    float cover = 0;
    const auto bar = [&](float cx, float half, float top, float bottom) {
      const float across = std::clamp((half - std::fabs(x - cx)) / one + 0.5f, 0.0f, 1.0f);
      const float down = std::clamp((std::min(y - top, bottom - y)) / one + 0.5f, 0.0f, 1.0f);
      cover = std::max(cover, across * down);
    };
    float px = 0.11f, size = 1, last_x = 0, last_top = 0;
    for (int i = 0; i < 9; i++, px += 0.34f * size, size *= 0.72f) {
      const float foot = horizon + 0.03f + 0.21f * size, top = foot - 0.56f * size;
      bar(px, 0.0048f * size, top, foot + 0.02f);
      bar(px, 0.052f * size, top + 0.045f * size, top + 0.056f * size);
      bar(px, 0.040f * size, top + 0.095f * size, top + 0.104f * size);
      for (const float arm : {-0.046f, 0.046f}) {
        const float ax = px + arm * size, ay = top + 0.036f * size;
        bar(ax, 0.0035f * size, ay - 0.004f * size, ay + 0.012f * size);
        if (i) {  // the wire from the pole before, hanging a little
          const float size0 = size / 0.72f, bx = last_x + arm * size0, by = last_top + 0.036f * size0;
          if (x >= bx && x <= ax) {
            const float t = (x - bx) / (ax - bx);
            const float wire = by + (ay - by) * t + 0.075f * size0 * 4 * t * (1 - t);
            const float slope = std::fabs((ay - by) + 0.3f * size0 * (1 - 2 * t)) / (ax - bx);
            const float d = std::fabs(y - wire) / std::sqrt(1 + slope * slope);
            cover = std::max(cover, std::clamp((0.0011f * size0 - d) / one + 0.5f, 0.0f, 1.0f) * 0.9f);
          }
        }
      }
      last_x = px, last_top = top;
    }
    return cover;
  }

  uint32_t pixel(int ix, int iy, const std::vector<float>* ridge) const {
    const float x = (float(ix) + 0.5f) / float(h), y = (float(iy) + 0.5f) / float(h);
    const float one = 1.0f / float(h), up = std::clamp(1 - y / horizon, 0.0f, 1.0f);
    // the sky, from the glow at the horizon up into the night
    Rgb c = mix({0.98f, 0.62f, 0.27f}, {0.86f, 0.27f, 0.13f}, step(0, 0.34f, up));
    c = mix(c, {0.42f, 0.07f, 0.09f}, step(0.24f, 0.70f, up));
    c = mix(c, {0.09f, 0.03f, 0.06f}, step(0.58f, 1.1f, up));
    const float sx = sun * float(w) / float(h), sy = horizon - 0.115f, d = std::hypot(x - sx, y - sy);
    c = mix(c, {1.0f, 0.74f, 0.38f}, 0.75f * std::exp(-d * 4.6f));
    c = mix(c, {1.0f, 0.93f, 0.72f}, std::clamp((0.118f - d) / one + 0.5f, 0.0f, 1.0f));
    // long thin clouds, lit from below
    const float cloud = step(0.50f, 0.78f, rough(x * 1.5f + 8, y * 13, 5)) * step(0.02f, 0.25f, up) * (1 - 0.6f * up);
    c = mix(c, mix({0.55f, 0.13f, 0.12f}, {1.0f, 0.60f, 0.32f}, std::exp(-d * 2.4f)), cloud * 0.62f);
    static const Rgb layer[5] = {
        {0.74f, 0.27f, 0.17f}, {0.52f, 0.14f, 0.11f}, {0.31f, 0.075f, 0.08f}, {0.15f, 0.04f, 0.05f}, {0.035f, 0.016f, 0.022f}};
    for (int l = 0; l < 5; l++) {
      const float top = ridge[l][size_t(ix)], in = std::clamp((y - top) / one + 0.5f, 0.0f, 1.0f);
      if (l == 4) c = mix(c, {0.035f, 0.016f, 0.022f}, poles(x, y));
      if (in <= 0) continue;
      // dust in the valleys, brightest under the sun
      const float dust = l < 4 ? step(0, 0.13f, y - top) * (0.42f - 0.08f * float(l)) : 0;
      c = mix(c, mix(layer[l], {0.93f, 0.42f, 0.22f}, dust * std::exp(-std::fabs(x - sx) * 1.1f)), in);
    }
    const float grain = (hash(ix, iy) - 0.5f) * 0.022f;
    const float edge = std::hypot((float(ix) / float(w) - 0.5f) * 1.1f, float(iy) / float(h) - 0.5f);
    const float dark = 1 - 0.55f * step(0.42f, 0.85f, edge);
    return rgba({c.r * dark + grain, c.g * dark + grain, c.b * dark + grain});
  }
};

}  // namespace port
