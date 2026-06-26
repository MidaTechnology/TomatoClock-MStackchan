#include "TouchController.h"
#include "Config.h"

TouchEvent TouchController::update(uint32_t nowMs, AppState state, bool settingsOpen) {
  const auto detail = M5.Touch.getDetail();
  const bool down = detail.isPressed();
  const bool sleeping = state == AppState::SLEEPY;
  settingFieldHint_ = 255;

  if (down && !pressed_ && static_cast<uint32_t>(nowMs - lastChangeMs_) >= Config::TOUCH_DEBOUNCE_MS) {
    pressed_ = true;
    longSent_ = false;
    startX_ = detail.x;
    startY_ = detail.y;
    pressedAtMs_ = nowMs;
    lastChangeMs_ = nowMs;
    suppressRelease_ = sleeping;
    if (sleeping) return TouchEvent::WAKE;
  }

  if (down && pressed_ && !longSent_ &&
      static_cast<uint32_t>(nowMs - pressedAtMs_) >= Config::LONG_PRESS_MS) {
    longSent_ = true;
    return TouchEvent::LONG_PRESS;
  }

  if (!down && pressed_) {
    pressed_ = false;
    lastChangeMs_ = nowMs;
    if (longSent_ || suppressRelease_) {
      suppressRelease_ = false;
      return TouchEvent::NONE;
    }
    const int16_t width = M5.Display.width();
    if (settingsOpen) {
      if (startX_ <= 80 && startY_ <= 64) return TouchEvent::SETTINGS;

      const int16_t rowCenters[] = {62, 96, 130, 164, 198};
      for (uint8_t i = 0; i < 5; ++i) {
        if (startY_ >= rowCenters[i] - 18 && startY_ <= rowCenters[i] + 18) {
          if (startX_ >= 170 && startX_ <= 210) {
            settingFieldHint_ = i;
            return TouchEvent::LEFT;
          }
          if (startX_ >= width - 62 && startX_ <= width - 18) {
            settingFieldHint_ = i;
            return TouchEvent::RIGHT;
          }
          return TouchEvent::NONE;
        }
      }
      return TouchEvent::NONE;
    }
    if (state == AppState::IDLE) {
      if (startX_ >= width - 80 && startY_ <= 64) return TouchEvent::SETTINGS;
      const int32_t dx = startX_ - 160;
      const int32_t dy = startY_ - 109;
      if (dx * dx + dy * dy <= 70 * 70) return TouchEvent::CENTER;
      if (startX_ >= 55 && startX_ <= 115 && startY_ >= 165 && startY_ <= 220)
        return TouchEvent::LEFT;
      if (startX_ >= 205 && startX_ <= 265 && startY_ >= 165 && startY_ <= 220)
        return TouchEvent::RIGHT;
      return TouchEvent::NONE;
    }
    return TouchEvent::CENTER;
  }
  return TouchEvent::NONE;
}
