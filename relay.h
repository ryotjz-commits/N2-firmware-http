#pragma once
#include <Arduino.h>
enum RelaySource : uint8_t { SRC_BUTTON, SRC_WEB, SRC_CLOUDFLARE, SRC_CLOUD = SRC_CLOUDFLARE, SRC_TIMER, SRC_SCHEDULE, SRC_BOOT };
class Relay {
public:
  void begin();
  void setRelay(uint8_t channel, bool state, RelaySource source);
  bool getRelay(uint8_t channel) const;
private: bool states[4]={false,false,false,false};
};
extern Relay relay;
