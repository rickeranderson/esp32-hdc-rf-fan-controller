#include "frames.h"
#include <cassert>
#include <cstdlib>

int main() {
  for (int code : {1591, 1583, 1567, 1597, 1595, 1598}) {
    auto tx = fanrf::protocol11(code);
    assert(tx.size() == 78);
    for (int start = 0; start < 78; start += 26) {
      int decoded = 0;
      for (int j = start; j < start + 24; j += 2) {
        assert((tx[j] == -332 && tx[j+1] == 664) ||
               (tx[j] == -664 && tx[j+1] == 332));
        decoded = (decoded << 1) | (tx[j] == -664);
      }
      assert(decoded == code);
      assert(tx[start+24] == -11952 && tx[start+25] == 332);
    }
  }
  fanrf::Memory saved{};
  fanrf::Frame last{};
  std::vector<int32_t> x;
  for (int i = 0; i < 13; ++i) {
    int mark = i % 2 ? 640 : 320;
    x.push_back(mark);
    x.push_back(i == 12 ? -5000 : mark - 1000);
  }
  assert(fanrf::burst(saved, 5).empty());
  assert(!fanrf::learn(x, last, saved, 5));
  x[0] = 640;
  assert(!fanrf::learn(x, last, saved, 5));
  x[0] = 620;
  assert(fanrf::learn(x, last, saved, 5));
  assert(fanrf::burst(saved, 4).empty());
  auto y = fanrf::burst(saved, 5);
  assert(y.size() == 104 && y[0] == 630);
  for (int n = 0; n < 4; ++n) {
    int total = 0;
    for (int i = 0; i < 26; ++i) total += std::abs(y[26*n+i]);
    assert(total == 25100);
  }
  x.pop_back();
  assert(fanrf::learn(x, last, saved, 5));
  x[3] = 320;
  assert(!fanrf::learn(x, last, saved, 5));
  x.clear();
  assert(!fanrf::learn(x, last, saved, 5));
}
