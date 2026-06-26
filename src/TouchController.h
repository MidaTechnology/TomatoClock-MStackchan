#pragma once

#include <M5Unified.h>
#include "AppTypes.h"

class TouchController {
 public:
  TouchEvent update(uint32_t nowMs, AppState state, bool settingsOpen);
  uint8_t settingFieldHint() const { return settingFieldHint_; }

 private:
  bool pressed_ = false;
  bool longSent_ = false;
  bool suppressRelease_ = false;
  uint8_t settingFieldHint_ = 255;
  int16_t startX_ = 0;
  int16_t startY_ = 0;
  uint32_t pressedAtMs_ = 0;
  uint32_t lastChangeMs_ = 0;
};
