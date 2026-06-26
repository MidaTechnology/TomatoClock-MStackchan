#pragma once

#include <stdint.h>
#include "AppTypes.h"

class LightController {
 public:
  void begin(bool enabled);
  void setEnabled(bool enabled);
  bool isEnabled() const { return enabled_; }
  void play(LightEffect effect, uint32_t nowMs);
  void startSleepy(uint32_t nowMs);
  void stop();
  void update(uint32_t nowMs);

 private:
  void render();
  void clear();

  LightEffect effect_ = LightEffect::NONE;
  uint32_t startedMs_ = 0;
  uint32_t lastFrameMs_ = 0;
  uint8_t frame_ = 0;
  bool enabled_ = true;
};
