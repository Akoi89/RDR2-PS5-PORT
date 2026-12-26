// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// Talking to the payload: what it is told goes into its file before it is sent (src/handoff.h),
// what it reports comes back over a local connection.
#pragma once

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "../src/handoff.h"

namespace port {

struct Report {
  std::string title, version, settings, log;
};

// Fills the payload's block in; false when this isn't our payload or the settings don't fit.
inline bool fill(std::vector<unsigned char>& elf, unsigned short tell_port, bool play, const std::string& launcher,
                 const std::string& settings) {
  handoff h = {};
  std::memcpy(h.mark, HANDOFF_MARK, sizeof(HANDOFF_MARK));
  const auto at = std::search(elf.begin(), elf.end(), h.mark, h.mark + sizeof(h.mark));
  if (at == elf.end() || size_t(elf.end() - at) < sizeof(h) || settings.size() >= sizeof(h.settings) ||
      launcher.size() >= sizeof(h.launcher) || std::search(at + 1, elf.end(), h.mark, h.mark + sizeof(h.mark)) != elf.end())
    return false;
  h.tell_port = tell_port, h.play = play;
  std::memcpy(h.launcher, launcher.data(), launcher.size());
  std::memcpy(h.settings, settings.data(), settings.size());
  std::memcpy(&*at, &h, sizeof(h));
  return true;
}

inline bool read_report(const std::string& got, Report& r) {
  std::string* const parts[] = {&r.title, &r.version, &r.settings, &r.log};
  size_t at = 0;
  for (std::string* p : parts) {
    const size_t end = got.find('\0', at);
    if (end == std::string::npos) return false;
    *p = got.substr(at, end - at), at = end + 1;
  }
  return true;
}

}  // namespace port
