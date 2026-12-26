// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// Draws ImGui's triangles on the CPU, the same on the Mac and on the PS5, so the preview is what the
// console shows. The idea is elripalda/gta4-ps5's hub preview; rectangles, nearly everything the
// launcher draws, have a quick way of their own.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "imgui.h"

namespace port {

struct Texture {
  int w = 0, h = 0;
  const uint32_t* px = nullptr;  // RGBA, the red in the lowest byte
  bool solid = false;            // nothing in it can be seen through
};

class Raster {
 public:
  Raster(int w, int h) : w_(w), h_(h), px_(size_t(w) * size_t(h)) {}
  const std::vector<uint32_t>& pixels() const { return px_; }

  void draw(ImDrawData* data) {
    if (data->Textures)
      for (ImTextureData* t : *data->Textures) keep(t);
    for (const ImDrawList* list : data->CmdLists)
      for (const ImDrawCmd& cmd : list->CmdBuffer) {
        clip_[0] = std::max(0, int(cmd.ClipRect.x)), clip_[1] = std::max(0, int(cmd.ClipRect.y));
        clip_[2] = std::min(w_, int(std::ceil(cmd.ClipRect.z))), clip_[3] = std::min(h_, int(std::ceil(cmd.ClipRect.w)));
        tex_ = reinterpret_cast<const Texture*>(cmd.GetTexID());
        const ImDrawIdx* idx = list->IdxBuffer.Data + cmd.IdxOffset;
        const ImDrawVert* v = list->VtxBuffer.Data + cmd.VtxOffset;
        for (unsigned i = 0; i + 2 < cmd.ElemCount;) {
          if (i + 5 < cmd.ElemCount && rectangle(v, idx + i)) {
            i += 6;
            continue;
          }
          triangle(v[idx[i]], v[idx[i + 1]], v[idx[i + 2]]);
          i += 3;
        }
      }
  }

 private:
  // ImGui's own textures (the letters): it draws them in memory and we read them there.
  static void keep(ImTextureData* t) {
    auto* mine = static_cast<Texture*>(t->BackendUserData);
    if (t->Status == ImTextureStatus_WantDestroy) {
      delete mine;
      t->BackendUserData = nullptr;
      t->SetTexID(ImTextureID_Invalid);
      t->SetStatus(ImTextureStatus_Destroyed);
    } else if (t->Status != ImTextureStatus_OK) {
      if (!mine) t->BackendUserData = mine = new Texture;
      *mine = {t->Width, t->Height, static_cast<const uint32_t*>(t->GetPixels()), false};
      t->SetTexID(reinterpret_cast<ImTextureID>(mine));
      t->SetStatus(ImTextureStatus_OK);
    }
  }

  static uint32_t scale(uint32_t c, uint32_t by) {  // each part times by / 255
    if (by == 0xffffffff) return c;
    uint32_t out = 0;
    for (int s = 0; s < 32; s += 8) {
      const uint32_t v = ((c >> s) & 255) * ((by >> s) & 255) + 128;
      out |= ((v + (v >> 8)) >> 8) << s;
    }
    return out;
  }
  static void blend(uint32_t& d, uint32_t c) {
    const uint32_t a = c >> 24;
    if (a == 255) {
      d = c;
    } else if (a) {
      const uint32_t k = a + (a >> 7), n = 256 - k;
      d = 0xff000000 | (((c & 0xff00ff) * k + (d & 0xff00ff) * n) >> 8 & 0xff00ff) |
          (((c & 0xff00) * k + (d & 0xff00) * n) >> 8 & 0xff00);
    }
  }
  // the picture at (u, v) in 1/65536 of a pixel, between its four neighbours
  uint32_t sample(int64_t u, int64_t v) const {
    const auto at = [this](int64_t x, int64_t y) {
      return tex_->px[size_t(std::clamp<int64_t>(y, 0, tex_->h - 1)) * size_t(tex_->w) +
                      size_t(std::clamp<int64_t>(x, 0, tex_->w - 1))];
    };
    const int64_t x = u >> 16, y = v >> 16;
    const uint32_t fx = uint32_t(u >> 8 & 255), fy = uint32_t(v >> 8 & 255);
    const auto mix = [](uint32_t a, uint32_t b, uint32_t f) {
      return (((a & 0xff00ff) * (256 - f) + (b & 0xff00ff) * f) >> 8 & 0xff00ff) |
             ((a >> 8 & 0xff00ff) * (256 - f) + (b >> 8 & 0xff00ff) * f & 0xff00ff00);
    };
    if (!(fx | fy)) return at(x, y);
    return mix(mix(at(x, y), at(x + 1, y), fx), mix(at(x, y + 1), at(x + 1, y + 1), fx), fy);
  }

  // Two triangles that make an upright rectangle of one colour. False when they don't.
  bool rectangle(const ImDrawVert* v, const ImDrawIdx* i) {
    if (i[0] != i[3] || i[2] != i[4]) return false;
    const ImDrawVert &a = v[i[0]], &b = v[i[1]], &c = v[i[2]], &d = v[i[5]];
    if (a.pos.y != b.pos.y || b.pos.x != c.pos.x || c.pos.y != d.pos.y || d.pos.x != a.pos.x || a.col != b.col ||
        a.col != c.col || a.col != d.col || a.pos.x > c.pos.x || a.pos.y > c.pos.y || a.uv.y != b.uv.y ||
        a.uv.x != d.uv.x || c.uv.x != b.uv.x || c.uv.y != d.uv.y)
      return false;
    const auto edge = [](float p) { return int(std::ceil(p - 0.5f)); };  // the first pixel whose middle is inside
    const int x0 = std::max(clip_[0], edge(a.pos.x)), x1 = std::min(clip_[2], edge(c.pos.x));
    const int y0 = std::max(clip_[1], edge(a.pos.y)), y1 = std::min(clip_[3], edge(c.pos.y));
    if (x0 >= x1 || y0 >= y1) return true;
    const bool plain = !tex_ || (a.uv.x == c.uv.x && a.uv.y == c.uv.y);
    const uint32_t flat = plain ? scale(a.col, texel(a.uv)) : 0;
    const double su = plain ? 0 : double(c.uv.x - a.uv.x) * tex_->w / double(c.pos.x - a.pos.x) * 65536;
    const double sv = plain ? 0 : double(c.uv.y - a.uv.y) * tex_->h / double(c.pos.y - a.pos.y) * 65536;
    const auto near = [](double t) { return int64_t(std::floor(t / 256 + 0.5)) * 256; };
    const int64_t u0 = near(plain ? 0 : double(a.uv.x) * tex_->w * 65536 + (x0 + 0.5 - double(a.pos.x)) * su - 32768);
    const bool same = !plain && std::fabs(su - 65536) < 1e-3 && !(u0 & 0xffff) && u0 >= 0 && (u0 >> 16) + x1 - x0 <= tex_->w;
    for (int y = y0; y < y1; y++) {
      uint32_t* row = &px_[size_t(y) * size_t(w_)];
      if (plain) {
        for (int x = x0; x < x1; x++) blend(row[x], flat);
        continue;
      }
      const int64_t tv = near(double(a.uv.y) * tex_->h * 65536 + (y + 0.5 - double(a.pos.y)) * sv - 32768);
      if (same && !(tv & 0xffff) && tv >= 0 && tv >> 16 < tex_->h) {  // pixel for pixel
        const uint32_t* from = tex_->px + (tv >> 16) * tex_->w + (u0 >> 16);
        if (tex_->solid && a.col == 0xffffffff) std::copy(from, from + (x1 - x0), row + x0);
        else
          for (int x = x0; x < x1; x++) blend(row[x], scale(from[x - x0], a.col));
        continue;
      }
      const double tu = double(a.uv.x) * tex_->w * 65536 + (x0 + 0.5 - double(a.pos.x)) * su - 32768;
      for (int x = x0; x < x1; x++) blend(row[x], scale(sample(near(tu + (x - x0) * su), tv), a.col));
    }
    return true;
  }
  uint32_t texel(ImVec2 uv) const {
    return tex_ ? sample(int64_t(uv.x * float(tex_->w) * 65536) - 32768, int64_t(uv.y * float(tex_->h) * 65536) - 32768)
                : 0xffffffff;
  }

  void triangle(const ImDrawVert& a, const ImDrawVert& b, const ImDrawVert& c) {
    const float area = (b.pos.x - a.pos.x) * (c.pos.y - a.pos.y) - (b.pos.y - a.pos.y) * (c.pos.x - a.pos.x);
    if (std::fabs(area) < 1e-6f) return;
    const int y0 = std::max(clip_[1], int(std::floor(std::min({a.pos.y, b.pos.y, c.pos.y}))));
    const int y1 = std::min(clip_[3], int(std::ceil(std::max({a.pos.y, b.pos.y, c.pos.y}))));
    const int x0 = std::max(clip_[0], int(std::floor(std::min({a.pos.x, b.pos.x, c.pos.x}))));
    const int x1 = std::min(clip_[2], int(std::ceil(std::max({a.pos.x, b.pos.x, c.pos.x}))));
    const bool plain = !tex_ || (a.uv.x == b.uv.x && a.uv.x == c.uv.x && a.uv.y == b.uv.y && a.uv.y == c.uv.y);
    const uint32_t flat = plain ? texel(a.uv) : 0;
    const bool one = a.col == b.col && a.col == c.col;
    // a pixel exactly on an edge two triangles share belongs to one of them
    const float s = area > 0 ? 1.0f : -1.0f;
    const auto owns = [s](const ImDrawVert& p, const ImDrawVert& q) {
      const float dx = (q.pos.x - p.pos.x) * s, dy = (q.pos.y - p.pos.y) * s;
      return dy < 0 || (dy == 0 && dx > 0);
    };
    const bool oa = owns(b, c), ob = owns(c, a), oc = owns(a, b);
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++) {
        const float px = float(x) + 0.5f, py = float(y) + 0.5f;
        const float wa = ((b.pos.x - px) * (c.pos.y - py) - (b.pos.y - py) * (c.pos.x - px)) / area;
        const float wb = ((c.pos.x - px) * (a.pos.y - py) - (c.pos.y - py) * (a.pos.x - px)) / area;
        const float wc = ((a.pos.x - px) * (b.pos.y - py) - (a.pos.y - py) * (b.pos.x - px)) / area;
        if (wa < 0 || wb < 0 || wc < 0 || (wa == 0 && !oa) || (wb == 0 && !ob) || (wc == 0 && !oc)) continue;
        uint32_t col = a.col;
        if (!one) {
          col = 0;
          for (int k = 0; k < 32; k += 8)
            col |= uint32_t(float(a.col >> k & 255) * wa + float(b.col >> k & 255) * wb + float(c.col >> k & 255) * wc +
                            0.5f)
                   << k;
        }
        const uint32_t t = plain ? flat
                                 : texel(ImVec2(a.uv.x * wa + b.uv.x * wb + c.uv.x * wc,
                                                a.uv.y * wa + b.uv.y * wb + c.uv.y * wc));
        blend(px_[size_t(y) * size_t(w_) + size_t(x)], scale(t, col));
      }
  }

  int w_, h_, clip_[4] = {};
  const Texture* tex_ = nullptr;
  std::vector<uint32_t> px_;
};

}  // namespace port
