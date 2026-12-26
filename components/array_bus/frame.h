#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
namespace britton {
constexpr int N = 160;  // 10 ms, 16 kHz
constexpr uint32_t MIC = 0x4D494303, REF = 0x52454603, SILENT = 0x49444c03;
// Revision 3 uses the same DMA length in both directions. REF carries
// planar stereo. MIC uses the left plane for speech and pads the right.
struct StereoBlock {
  int16_t left[N], right[N];
};
struct Frame {
  uint32_t kind, seq;
  StereoBlock audio;
  uint32_t checksum;
  uint32_t hash() const {
    uint32_t h = 2166136261u;
    const auto *bytes = reinterpret_cast<const unsigned char *>(this);
    for (size_t i=0; i<offsetof(Frame,checksum); ++i) h = (h ^ bytes[i])*16777619u;
    return h;
  }
  void seal(uint32_t type, uint32_t counter) {
    if(type==SILENT) audio={};
    if(type==MIC) std::fill_n(audio.right,N,0);
    kind=type; seq=counter; checksum=hash();
  }
  bool valid(uint32_t type) const { return kind==type && checksum==hash(); }
};
static_assert(sizeof(Frame)==652);
}
