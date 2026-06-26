#pragma once

#include <M5Unified.h>
#include "AppTypes.h"

class FaceRenderer {
 public:
  void begin(uint8_t brightness);
  void setBrightness(uint8_t brightness);
  void render(AppState state, Emotion emotion, uint32_t nowMs, uint32_t remainingMs,
              uint32_t selectedMinutes, uint16_t completedToday, uint8_t progress,
              bool settingsOpen, uint8_t settingField, const Settings& settings);

 private:
  void drawFace(Emotion emotion, bool blink, int16_t centerY);
  void drawTomatoBody(int16_t centerY);
  void drawSmallSleepyTomato(int16_t centerX, int16_t centerY, uint32_t nowMs);
  void drawGrowth(uint8_t progress);
  void drawEyes(Emotion emotion, bool blink, int16_t centerY);
  void drawMouth(Emotion emotion, int16_t centerY);
  void drawHome(uint32_t minutes, uint16_t completedToday);
  void drawSleepy(uint32_t nowMs);
  void drawTimer(uint32_t remainingMs, uint8_t progress);
  void drawSettings(uint8_t field, const Settings& settings);
  bool blinking(uint32_t nowMs);

  M5Canvas canvas_{&M5.Display};
  uint32_t nextBlinkMs_ = 0;
  uint32_t blinkUntilMs_ = 0;
  uint32_t lastSleepClockReadMs_ = 0;
  uint32_t sleepDateKey_ = 0;
  uint32_t sleepSecondOfDay_ = 0;
  bool sleepClockValid_ = false;
  char sleepDateText_[16] = "---- -- --";
  char sleepTimeText_[8] = "--:--";
};
