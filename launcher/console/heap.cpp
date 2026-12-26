// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// new and delete, out of the launcher's own memory (heap.hpp).
#include "heap.hpp"

#include <new>

extern "C" {
size_t sceKernelGetDirectMemorySize();
int sceKernelAllocateDirectMemory(int64_t from, int64_t to, size_t size, size_t align, int type, int64_t* at);
int sceKernelMapDirectMemory(void** address, size_t size, int prot, int flags, int64_t at, size_t align);
}

namespace {
constexpr size_t kPool = size_t(96) << 20, kAlign = 0x200000;
constinit port::Heap g_heap;
constinit std::atomic_flag g_busy;
}  // namespace

port::Heap& port::heap() { return g_heap; }

void* port::take(size_t n) {
  while (g_busy.test_and_set(std::memory_order_acquire)) {}
  if (!g_heap.ready()) {
    int64_t at = 0;
    void* memory = nullptr;
    if (sceKernelAllocateDirectMemory(0, int64_t(sceKernelGetDirectMemorySize()), kPool, kAlign, 12, &at) < 0 ||
        sceKernelMapDirectMemory(&memory, kPool, 3, 0, at, kAlign) < 0)
      stop("no memory");
    g_heap.begin(memory, kPool);
  }
  void* const p = g_heap.take(n);
  g_busy.clear(std::memory_order_release);
  if (!p) stop("out of memory");
  return p;
}

void port::give(void* p) {
  while (g_busy.test_and_set(std::memory_order_acquire)) {}
  g_heap.give(p);
  g_busy.clear(std::memory_order_release);
}

void* operator new(size_t n) { return port::take(n); }
void* operator new[](size_t n) { return port::take(n); }
void operator delete(void* p) noexcept { port::give(p); }
void operator delete[](void* p) noexcept { port::give(p); }
void operator delete(void* p, size_t) noexcept { port::give(p); }
void operator delete[](void* p, size_t) noexcept { port::give(p); }
