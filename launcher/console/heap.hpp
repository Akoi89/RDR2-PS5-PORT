// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// The launcher's own memory. The PS5's C library has only a few megabytes for an app, and one picture
// of the whole screen takes eight.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace port {

// Hands out pieces of one block of memory: the first free one that is long enough. Safe from any thread.
class Heap {
 public:
  constexpr Heap() = default;
  bool ready() const { return size_ != 0; }
  void begin(void* at, size_t size) {  // `at` and `size`: whole pages
    free_ = static_cast<Piece*>(at), *free_ = {size, nullptr}, size_ = left_ = least_ = size;
  }
  void* take(size_t n) {
    if (n > size_) return nullptr;
    n = (n + sizeof(Piece) + 15) & ~size_t(15);  // the piece's own size goes in front
    for (Piece** at = &free_; *at; at = &(*at)->next) {
      Piece* const p = *at;
      if (p->size < n) continue;
      if (p->size - n >= 64) {
        Piece* const rest = reinterpret_cast<Piece*>(reinterpret_cast<uint8_t*>(p) + n);
        *rest = {p->size - n, p->next}, *at = rest, p->size = n;
      } else {
        *at = p->next;
      }
      left_ -= p->size, least_ = left_ < least_ ? left_ : least_;
      return p + 1;
    }
    return nullptr;
  }
  void give(void* what) {
    if (!what) return;
    Piece *const p = static_cast<Piece*>(what) - 1, *before = nullptr, *after = free_;
    while (after && after < p) before = after, after = after->next;
    left_ += p->size, p->next = after;
    if (after && next_to(p) == after) p->size += after->size, p->next = after->next;
    if (!before) free_ = p;
    else if (next_to(before) == p) before->size += p->size, before->next = p->next;
    else before->next = p;
  }
  size_t left() const { return left_; }
  size_t least() const { return least_; }  // the least there ever was

 private:
  struct Piece {
    size_t size;
    Piece* next;
  };
  static_assert(sizeof(Piece) == 16);
  static Piece* next_to(Piece* p) { return reinterpret_cast<Piece*>(reinterpret_cast<uint8_t*>(p) + p->size); }
  Piece* free_ = nullptr;  // by address
  size_t size_ = 0, left_ = 0, least_ = 0;
};

[[noreturn]] void stop(const char* why);  // main.cpp
void* take(size_t n);
void give(void* p);
Heap& heap();

}  // namespace port
