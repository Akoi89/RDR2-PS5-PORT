// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// Runs the console's own launcher program against a stand-in PS5: its screen memory, its controller and
// its ELF loader. The player waits for the report, turns 60 fps on, looks at the log and presses PLAY.
// Run from launcher/, with build/app0 in place. A picture of each stop: build/console-<n>.ppm
#define LOADER_PORT 47921
#define APP_FOLDER "build/app0"
#define main launcher_main
#include "../../launcher/console/main.cpp"
#undef main
#include "../../launcher/console/heap.cpp"

#include <atomic>
#include <chrono>
#include <fstream>
#include <random>
#include <mutex>
#include <thread>

#include <sys/mman.h>

static int g_bad, g_all;
#define CHECK(ok) (g_all++, (ok) ? (void)0 : (g_bad++, (void)std::printf("FAIL line %d: %s\n", __LINE__, #ok)))

static uint8_t* g_buffers[2];
static int g_flips, g_up = -1, g_waits, g_twice, g_slept;
static std::mutex g_lock;
static std::vector<std::vector<unsigned char>> g_sent;  // what the loader was given
static std::atomic<bool> g_told{false};

// The place of a pixel, as ps5-native-app-boilerplate's demo_renderer.cpp has it
static size_t place(uint32_t x, uint32_t y) {
  const uint32_t in = ((y << 4) & 0x70) ^ ((y << 5) & 0xf00) ^ ((y << 9) & 0x1000) ^ ((y << 8) & 0x4000) ^ ((x << 2) & 0xc) ^
                      ((x << 5) & 0x380) ^ ((x << 4) & 0x400) ^ ((x << 6) & 0x800) ^ ((x << 9) & 0xa000);
  return (size_t((y >> 7) * 15 + (x >> 7)) << 16) + in;
}
static uint32_t pixel(uint32_t x, uint32_t y) {
  uint32_t v = 0;
  if (g_up >= 0) std::memcpy(&v, g_buffers[g_up] + place(x, y), 4);
  return v;
}
static void picture(int n) {
  std::ofstream f("build/console-" + std::to_string(n) + ".ppm", std::ios::binary);
  f << "P6\n1920 1080\n255\n";
  std::string row(1920 * 3, 0);
  for (uint32_t y = 0; y < 1080; y++) {
    for (uint32_t x = 0; x < 1920; x++) {
      const uint32_t v = pixel(x, y);
      for (uint32_t k = 0; k < 3; k++) row[x * 3 + k] = char(v >> 8 * k);
    }
    f.write(row.data(), std::streamsize(row.size()));
  }
}

static handoff given(size_t i) {
  const std::lock_guard<std::mutex> hold(g_lock);
  handoff h = {};
  if (i >= g_sent.size()) return h;
  const std::string all(g_sent[i].begin(), g_sent[i].end());
  const size_t at = all.find(std::string(HANDOFF_MARK, sizeof(HANDOFF_MARK)));
  if (at != std::string::npos) std::memcpy(&h, &all[at], sizeof(h));
  return h;
}
static size_t sent() {
  const std::lock_guard<std::mutex> hold(g_lock);
  return g_sent.size();
}

// The game's artwork, as src/pictures.h makes it: one colour all over
static bool g_artwork, g_had_artwork;
static void make_artwork() {
  const int32_t size[4] = {1920, 1080, 600, 200};
  std::string all("PIC1");
  all.append(reinterpret_cast<const char*>(size), 16);
  for (int i = 0; i < 1920 * 1080; i++) all += "\x28\x78\xc8";
  all.append(600 * 200 * 4, '\xff');
  std::ofstream(APP_FOLDER "/assets/game1.pic", std::ios::binary) << all;
}

// The console's loader; it isn't there until the player has seen the launcher say so.
static void loader() {
  const int in = socket(AF_INET, SOCK_STREAM, 0), on = 1;
  setsockopt(in, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
  sockaddr_in at = port::local(LOADER_PORT);
  if (bind(in, reinterpret_cast<sockaddr*>(&at), sizeof(at)) || listen(in, 4)) std::printf("the test's port is in use\n"), std::_Exit(1);
  for (;;) {
    const int fd = accept(in, nullptr, nullptr);
    std::vector<unsigned char> elf;
    unsigned char buf[16384];
    for (ssize_t n; (n = recv(fd, buf, sizeof(buf), 0)) > 0;) elf.insert(elf.end(), buf, buf + n);
    close(fd);
    {
      const std::lock_guard<std::mutex> hold(g_lock);
      g_sent.push_back(elf);
    }
    const handoff h = given(sent() - 1);
    if (!h.tell_port) continue;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const int back = socket(AF_INET, SOCK_STREAM, 0);
    const sockaddr_in to = port::local(h.tell_port);
    if (g_artwork) make_artwork();
    if (connect(back, reinterpret_cast<const sockaddr*>(&to), sizeof(to)) == 0) {
      static const char kAnswer[] = "CUSA08519\0" "01.32\0# mine\nfps=30\n\0found the game\nfps: 30\ndone\n";
      send(back, kAnswer, sizeof(kAnswer), 0);
      g_told = true;
    }
    close(back);
  }
}

// What the player does: each press once the screen has rested a moment
static uint32_t player() {
  static int step = 0, rest = 0, held = 0;
  static int flips = 0;
  if (held && --held) return 0;
  if (g_flips != flips || g_flips < 5) return flips = g_flips, rest = 0, 0;
  if (++rest < 12) return 0;
  rest = 0, held = 4;
  static constexpr uint32_t kDo[] = {0x4000, 0x800, 0x20, 0x800, 0x2000, 0x4000};  // retry R1 right R1 circle cross
  if (step == 1 && !g_told) return 0;
  picture(step);
  switch (step) {
    case 0:  // nobody at the loader's port
      CHECK(sent() == 0 && pixel(300, 716) != 0xffd2e8f4);
      CHECK(((pixel(1500, 560) & 0xffffff) == 0xc87828) == g_had_artwork);
      std::thread(loader).detach();
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
      break;
    case 1:  // the report is in: PLAY is lit, the sun is where it was painted, or the artwork came
      CHECK(sent() == 1 && given(0).tell_port && !given(0).play);
      CHECK((pixel(300, g_artwork ? 664 : 716) & 0xffffff) == 0xd2e8f4);
      if (g_artwork) CHECK((pixel(1500, 560) & 0xffffff) == 0xc87828 && (pixel(400, 300) & 0xffffff) == 0xffffff);
      else CHECK((pixel(1300, 520) & 255) > 230);
      break;
  }
  return step < 6 ? kDo[step++] : 0;
}

// The game's own tile: the same program, with assets/start beside it. It sends the payload once and
// ends, and the game's picture stays up all the while.
static bool g_game_tile, g_triangle, g_pressed_late;  // and with Triangle held, before it opens or right after: the launcher's pages
static int g_hidden;
[[noreturn]] static void game_tile_closed(const char* path) {
  for (int i = 0; i < 200 && !sent(); i++) std::this_thread::sleep_for(std::chrono::milliseconds(5));
  const handoff h = given(0);
  CHECK(!std::strcmp(path, "exit") && sent() == 1 && !g_flips && !g_hidden);
  CHECK(h.play && !h.tell_port && !std::strcmp(h.launcher, "PPSA91898") && !h.settings[0]);
  std::printf("the game's tile: %d/%d checks passed\n", g_all - g_bad, g_all);
  std::fflush(stdout);
  std::_Exit(g_bad != 0);
}

extern "C" {
size_t sceKernelGetDirectMemorySize() { return size_t(12) << 30; }
// The console's own memory: whole pieces of 2 MB. new and delete work out of one of them too.
static struct {
  size_t size;
  int type;
} g_region[8];
int sceKernelAllocateDirectMemory(int64_t, int64_t, size_t size, size_t align, int type, int64_t* at) {
  static int next = 1;
  CHECK(size && size % 0x200000 == 0 && align == 0x200000 && next < 8);
  return *at = int64_t(next) << 32, g_region[next++] = {size, type}, 0;
}
int sceKernelMapDirectMemory(void** address, size_t size, int prot, int, int64_t at, size_t) {
  const auto region = g_region[at >> 32];
  CHECK(size == region.size && ((region.type == 12 && prot == 3) || (region.type == 3 && prot == 0x33)));
  *address = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
  return *address == MAP_FAILED ? -1 : 0;
}
int sceKernelSendNotificationRequest(unsigned, void* request, size_t size, int) {
  std::printf("FAIL: the launcher gave up: %.*s\n", int(size) - 45, static_cast<char*>(request) + 45);
  std::_Exit(1);
}
int sceKernelUsleep(unsigned) { return 0; }
int sceSystemServiceHideSplashScreen() { return g_hidden++, 0; }
int sceVideoOutOpen(int, int, int, const void*) { return 7; }
int sceVideoOutSetFlipRate(int, int) { return 0; }
int sceVideoOutSubmitFlip(int handle, int buffer, unsigned, int64_t) {
  if (buffer == g_up) g_twice++;  // it would draw into what is being shown
  return g_up = buffer, g_flips++, handle == 7 ? 0 : -1;
}
int sceVideoOutWaitVblank(int) {
  static int flips;
  if (g_flips == flips) g_slept++;
  flips = g_flips;
  if (++g_waits > 20000) std::printf("FAIL: the launcher never closed\n"), std::_Exit(1);
  std::this_thread::sleep_for(std::chrono::milliseconds(4));
  return 0;
}
void sceVideoOutSetBufferAttribute2(void*, uint64_t format, uint32_t tiling, uint32_t w, uint32_t h, uint64_t, uint32_t, uint64_t) {
  CHECK(format == 0x8000000022000000ull && !tiling && w == 1920 && h == 1080);
}
int sceVideoOutRegisterBuffers2(int, int, int, void* buffers, int count, void*, int, void*) {
  for (int i = 0; i < count; i++) g_buffers[i] = static_cast<uint8_t**>(buffers)[i * 4];
  return 0;
}
int sceUserServiceInitialize(void*) { return 0; }
int sceUserServiceGetInitialUser(int* user) { return *user = 1, 0; }
int scePadInit() { return 0; }
int scePadOpen(int user, int, int, const void*) { return user == 1 ? 3 : -1; }
int scePadReadState(int, void* data) {
  using clock = std::chrono::steady_clock;
  static const clock::time_point from = clock::now();
  static int reads = 0;
  const double t = std::chrono::duration<double>(clock::now() - from).count();
  uint8_t* d = static_cast<uint8_t*>(data);
  std::memset(d, 0, 120);
  // As on a PS5: nothing in the very first read, then the top bit alone for as long as a button is down that
  // was down before the app started (here the one that opened it, for a moment, or Triangle).
  const bool before = !g_pressed_late && (g_triangle ? !g_flips : t < 0.3);
  const uint32_t buttons = g_game_tile ? (!reads ? 0 : before || t < 0.06 ? 0x80000000 : g_flips ? player() :
                                          g_pressed_late && t > 0.2 ? 0x1000 : 0) :
                           !reads ? 0x4000 : player();
  reads++;
  std::memcpy(d, &buttons, 4), d[4] = d[5] = 128;
  return 0;
}
int sceSystemServiceLoadExec(const char* path, char* const*) {
  if (g_game_tile && !g_triangle) game_tile_closed(path);
  for (int i = 0; i < 200 && sent() < 2; i++) std::this_thread::sleep_for(std::chrono::milliseconds(5));
  const handoff h = given(1);
  CHECK(!std::strcmp(path, "exit") && sent() == 2);
  CHECK(h.play && !h.tell_port && !std::strcmp(h.launcher, g_triangle ? "PPSA91898" : "PPSA91899"));
  CHECK(std::string(h.settings) == "# mine\nfps=0\n");
  std::ifstream f(APP_FOLDER "/assets/rdr2-ps5-port.elf", std::ios::binary);
  const std::string elf((std::istreambuf_iterator<char>(f)), {});
  CHECK(g_sent.size() == 2 && g_sent[1].size() == elf.size());
  CHECK(!g_twice && g_slept >= 6 * 12);  // at each stop it rested, drawing nothing
  CHECK(port::heap().ready() && port::heap().least() > size_t(16) << 20);  // never close to the end of it
  std::printf("the launcher needed %zu MB\n", ((size_t(96) << 20) - port::heap().least()) >> 20);
  std::printf("%d/%d checks passed\n", g_all - g_bad, g_all);
  std::fflush(stdout);
  std::_Exit(g_bad != 0);
}
}

// Pieces taken and given back in any order: none may touch another, and all of it comes back.
static void memory() {
  static uint8_t room[1 << 20] __attribute__((aligned(16)));
  port::Heap h;
  CHECK(!h.ready() && !h.take(1));
  h.begin(room, sizeof(room));
  static struct {
    uint8_t* at;
    size_t size;
  } mine[200];
  std::mt19937 dice(7);
  int full = 0, wrong = 0;
  for (int i = 0; i < 200000; i++) {
    auto& m = mine[dice() % 200];
    if (m.at) {
      for (size_t k = 0; k < m.size; k += 97) wrong += m.at[k] != uint8_t(m.size + k);
      h.give(m.at), m.at = nullptr;
    } else if (m.size = dice() % (dice() % 8 ? 2000 : 90000), m.at = static_cast<uint8_t*>(h.take(m.size)); !m.at) {
      full++;
    } else {
      wrong += reinterpret_cast<uintptr_t>(m.at) % 16 != 0 || m.at < room || m.at + m.size > room + sizeof(room);
      for (size_t k = 0; k < m.size; k++) m.at[k] = uint8_t(m.size + k);
    }
  }
  for (auto& m : mine) h.give(m.at);
  CHECK(!wrong && full > 0 && h.left() == sizeof(room) && h.least() < sizeof(room) / 8);
  CHECK(h.take(sizeof(room) - 16) && !h.take(1) && !h.take(~size_t(0)) && !h.take(~size_t(0) - 20));
}

int main(int argc, char** argv) {
  g_artwork = argc > 1 && *argv[1] == 'a';
  g_had_artwork = g_artwork && std::ifstream(APP_FOLDER "/assets/game1.pic").good();
  if (argc > 1 && !g_artwork) {
    g_pressed_late = *argv[1] == 'l', g_game_tile = true, g_triangle = *argv[1] == 't' || g_pressed_late;
    if (g_triangle) return launcher_main();
    std::thread(loader).detach();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  } else {
    memory();
  }
  return launcher_main();
}
