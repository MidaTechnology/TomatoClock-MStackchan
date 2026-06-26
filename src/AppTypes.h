#pragma once

#include <stdint.h>

enum class AppState : uint8_t { BOOT, IDLE, FOCUS, CANCELLED, CELEBRATE, SLEEPY };
enum class Emotion : uint8_t { IDLE, FOCUSED, HAPPY, SLEEPY };
enum class Motion : uint8_t { NONE, SHAKE, CELEBRATE };
enum class LightEffect : uint8_t { NONE, SHAKE, CELEBRATE, SLEEPY };
enum class TouchEvent : uint8_t { NONE, LEFT, CENTER, RIGHT, SETTINGS, WAKE, LONG_PRESS };

struct Settings {
  uint8_t durationMinutes = 25;
  uint8_t volume = 120;
  uint8_t brightness = 160;
  bool motionEnabled = true;
  bool lightEnabled = true;
  bool musicEnabled = true;
};
