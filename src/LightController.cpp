#include "LightController.h"

#include <Arduino.h>
#include <M5StackChan.h>

void LightController::begin(bool enabled) {
  enabled_ = enabled;
  clear();
}

void LightController::setEnabled(bool enabled) {
  if (enabled_ == enabled) return;
  enabled_ = enabled;
  if (!enabled_) stop();
  Serial.printf("[Light] %s\n", enabled_ ? "ON" : "OFF");
}

void LightController::play(LightEffect effect, uint32_t nowMs) {
  effect_ = effect;
  startedMs_ = nowMs;
  lastFrameMs_ = 0;
  frame_ = 0;
  render();
}

void LightController::startSleepy(uint32_t nowMs) {
  play(LightEffect::SLEEPY, nowMs);
}

void LightController::stop() {
  effect_ = LightEffect::NONE;
  clear();
}

void LightController::update(uint32_t nowMs) {
  if (!enabled_ || effect_ == LightEffect::NONE) return;
  const uint32_t interval = effect_ == LightEffect::SLEEPY ? 120 : 80;
  if (static_cast<uint32_t>(nowMs - lastFrameMs_) < interval && lastFrameMs_) return;
  lastFrameMs_ = nowMs;
  ++frame_;
  render();
}

void LightController::render() {
  if (!enabled_) {
    clear();
    return;
  }

  switch (effect_) {
    case LightEffect::SHAKE: {
      const bool leftBright = (frame_ & 1) == 0;
      for (uint8_t i = 0; i < 12; ++i) {
        const bool leftSide = i < 6;
        const bool bright = leftSide == leftBright;
        M5StackChan.setRgbColor(i, bright ? 95 : 12, bright ? 7 : 0, 0);
      }
      M5StackChan.refreshRgb();
      break;
    }
    case LightEffect::CELEBRATE:
      for (uint8_t i = 0; i < 12; ++i) {
        const uint8_t phase = (i + frame_) % 4;
        if (phase == 0) {
          M5StackChan.setRgbColor(i, 110, 44, 0);
        } else if (phase == 1) {
          M5StackChan.setRgbColor(i, 80, 18, 0);
        } else {
          M5StackChan.setRgbColor(i, 18, 4, 0);
        }
      }
      M5StackChan.refreshRgb();
      break;
    case LightEffect::SLEEPY: {
      const uint8_t phase = frame_ % 24;
      const uint8_t wave = phase < 12 ? phase : 23 - phase;
      const uint8_t green = 10 + wave * 3;
      const uint8_t blue = 18 + wave * 4;
      M5StackChan.showRgbColor(0, green, blue);
      break;
    }
    default:
      clear();
      break;
  }
}

void LightController::clear() {
  M5StackChan.showRgbColor(0, 0, 0);
}
