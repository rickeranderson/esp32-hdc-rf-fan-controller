#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace fanrf {
using Frame = std::array<uint16_t, 25>;
using Memory = std::array<uint16_t, 150>;

// Arduino RC-Switch protocol 11 is inverted. Send data MSB first,
// then sync. Negative durations drive GDO0 low, positive high.
inline std::vector<int32_t> protocol11(uint16_t command) {
  constexpr int pulse = 332;
  std::vector<int32_t> out;
  out.reserve(78);
  for (int repeat = 0; repeat < 3; ++repeat) {
    for (int bit = 11; bit >= 0; --bit) {
      bool one = command & (1u << bit);
      out.push_back(one ? -2 * pulse : -pulse);
      out.push_back(one ? pulse : 2 * pulse);
    }
    out.push_back(-36 * pulse);
    out.push_back(pulse);
  }
  return out;
}

// FCC report sheets 11-14. Preserve the measured spaces, including the
// shorter first interval visible in the scope trace.
inline bool learn(const std::vector<int32_t> &x, Frame &last, Memory &saved, int slot) {
  if (slot < 0 || slot >= 6 || (x.size() != 25 && x.size() != 26)) return false;
  if (x.size() == 26 && x.back() > -4000) return false;
  Frame now{};
  int duration = 0;
  bool match = true;
  for (int i = 0; i < 25; ++i) {
    int64_t width = x[i];
    if (i % 2) width = -width;
    if (width < 150 || width > (i % 2 ? 1150 : 850)) return false;
    duration += width;
    now[i] = width;
    int delta = int(width) - last[i];
    if (delta < -180 || delta > 180) match = false;
  }
  if (duration < 10500 || duration > 15500) return false;
  if (!match || !last[0]) {
    last = now;
    return false;
  }
  for (int i = 0; i < 25; ++i)
    saved[slot * 25 + i] = (last[i] + now[i]) / 2;
  return true;
}

inline std::vector<int32_t> burst(const Memory &saved, int slot) {
  std::vector<int32_t> out;
  if (slot < 0 || slot >= 6 || !saved[slot * 25]) return out;
  out.reserve(104);
  for (int n = 0; n < 4; ++n) {
    int gap = 25100;
    for (int i = 0; i < 25; ++i) {
      int width = saved[slot * 25 + i];
      gap -= width;
      out.push_back(i % 2 ? -width : width);
    }
    out.push_back(-gap);
  }
  return out;
}
}  // namespace fanrf
