#pragma once
#include <atomic>
#include "esphome/core/component.h"
#include "esphome/components/microphone/microphone.h"
namespace esphome::array_link {
class Link : public microphone::Microphone, public Component {
 public:
  void setup() override;
  void start() override;
  void stop() override;
  void run();
  void loop() override;
  bool online() const;
 private:
  std::atomic<unsigned> listeners_{0};
  std::atomic<uint32_t> last_ms_{0};
};
}
