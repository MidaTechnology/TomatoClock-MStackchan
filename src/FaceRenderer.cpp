#include "FaceRenderer.h"
#include "Config.h"
#include "PlantSprites.h"

namespace {
bool isLeapYear(uint16_t year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

uint8_t daysInMonth(uint16_t year, uint8_t month) {
  switch (month) {
    case 2: return isLeapYear(year) ? 29 : 28;
    case 4:
    case 6:
    case 9:
    case 11: return 30;
    default: return 31;
  }
}

void incrementDay(uint16_t& year, uint8_t& month, uint8_t& day) {
  ++day;
  if (day <= daysInMonth(year, month)) return;
  day = 1;
  ++month;
  if (month <= 12) return;
  month = 1;
  ++year;
}

void applyHourOffset(uint16_t& year, uint8_t& month, uint8_t& day, uint8_t& hour, uint8_t offsetHours) {
  hour += offsetHours;
  while (hour >= 24) {
    hour -= 24;
    incrementDay(year, month, day);
  }
}

void applyPositiveSecondOffset(uint16_t& year, uint8_t& month, uint8_t& day, uint8_t& hour,
                               uint8_t& minute, uint8_t& second, uint16_t offsetSeconds) {
  uint32_t totalSeconds = static_cast<uint32_t>(hour) * 3600UL +
                          static_cast<uint32_t>(minute) * 60UL + second + offsetSeconds;
  while (totalSeconds >= 86400U) {
    totalSeconds -= 86400U;
    incrementDay(year, month, day);
  }
  hour = totalSeconds / 3600U;
  minute = (totalSeconds % 3600U) / 60U;
  second = totalSeconds % 60U;
}

uint32_t makeDateKey(uint16_t year, uint8_t month, uint8_t day) {
  return static_cast<uint32_t>(year) * 10000UL + static_cast<uint32_t>(month) * 100UL + day;
}

uint32_t secondDistance(uint32_t a, uint32_t b) {
  const uint32_t forward = a > b ? a - b : b - a;
  return min<uint32_t>(forward, 86400UL - forward);
}
}  // namespace

void FaceRenderer::begin(uint8_t brightness) {
  M5.Display.setBrightness(brightness);
  canvas_.setColorDepth(16);
  canvas_.createSprite(M5.Display.width(), M5.Display.height());
  canvas_.setTextDatum(middle_center);
}

void FaceRenderer::setBrightness(uint8_t brightness) { M5.Display.setBrightness(brightness); }

bool FaceRenderer::blinking(uint32_t nowMs) {
  if (!nextBlinkMs_) nextBlinkMs_ = nowMs + random(Config::BLINK_MIN_MS, Config::BLINK_MAX_MS);
  if (static_cast<int32_t>(nowMs - nextBlinkMs_) >= 0) {
    blinkUntilMs_ = nowMs + 130;
    nextBlinkMs_ = nowMs + random(Config::BLINK_MIN_MS, Config::BLINK_MAX_MS);
  }
  return static_cast<int32_t>(blinkUntilMs_ - nowMs) > 0;
}

void FaceRenderer::render(AppState state, Emotion emotion, uint32_t nowMs, uint32_t remainingMs,
                          uint32_t selectedMinutes, uint16_t completedToday, uint8_t progress,
                          bool settingsOpen, uint8_t settingField, const Settings& settings) {
  canvas_.fillSprite(Config::BG_COLOR);
  if (settingsOpen) {
    drawSettings(settingField, settings);
  } else {
    if (state == AppState::FOCUS) {
      drawGrowth(progress);
      drawTimer(remainingMs, progress);
    } else if (state == AppState::SLEEPY) {
      drawSmallSleepyTomato(160, 84, nowMs);
      drawSleepy(nowMs);
    } else {
      drawFace(emotion, blinking(nowMs), 109);
      drawHome(selectedMinutes, completedToday);
    }
  }
  canvas_.pushSprite(0, 0);
}

void FaceRenderer::drawGrowth(uint8_t progress) {
  const uint8_t frame = min<uint8_t>(PlantSprites::FRAME_COUNT - 1,
                                     (static_cast<uint16_t>(progress) * 16) / 100);
  canvas_.drawPng(PlantSprites::FRAMES[frame], PlantSprites::SIZES[frame],
                  100, 62, 0, 0, 0, 0, 1.25f, 1.25f, datum_t::top_left);
}

void FaceRenderer::drawFace(Emotion emotion, bool blink, int16_t centerY) {
  drawTomatoBody(centerY);
  drawEyes(emotion, blink, centerY);
  drawMouth(emotion, centerY);
}

void FaceRenderer::drawTomatoBody(int16_t centerY) {
  constexpr uint16_t tomatoShadow = 0xD1E5;
  constexpr uint16_t tomatoHighlight = 0xFDCC;
  constexpr uint16_t leafDark = 0x2B85;
  constexpr uint16_t leafLight = 0x5E8A;

  const int16_t centerX = 160;
  const int16_t topY = centerY - 58;

  canvas_.fillEllipse(centerX, centerY + 7, 66, 58, tomatoShadow);
  canvas_.fillEllipse(centerX, centerY + 2, 64, 58, Config::FACE_COLOR);
  canvas_.fillCircle(centerX - 35, centerY + 9, 33, Config::FACE_COLOR);
  canvas_.fillCircle(centerX + 35, centerY + 9, 33, Config::FACE_COLOR);
  canvas_.fillCircle(centerX, centerY + 37, 28, Config::FACE_COLOR);
  canvas_.fillEllipse(centerX - 24, centerY - 24, 15, 8, tomatoHighlight);

  canvas_.fillRoundRect(centerX - 5, topY - 11, 10, 20, 4, leafDark);
  canvas_.fillTriangle(centerX, topY + 6, centerX - 13, topY - 22, centerX + 13, topY - 22, leafLight);
  canvas_.fillTriangle(centerX - 5, topY + 9, centerX - 39, topY - 10, centerX - 13, topY - 18, leafLight);
  canvas_.fillTriangle(centerX + 5, topY + 9, centerX + 39, topY - 10, centerX + 13, topY - 18, leafLight);
  canvas_.fillTriangle(centerX - 2, topY + 8, centerX - 27, topY + 8, centerX - 18, topY - 14, leafDark);
  canvas_.fillTriangle(centerX + 2, topY + 8, centerX + 27, topY + 8, centerX + 18, topY - 14, leafDark);
  canvas_.fillTriangle(centerX, topY + 10, centerX - 12, topY - 6, centerX + 12, topY - 6, leafDark);
}

void FaceRenderer::drawSmallSleepyTomato(int16_t centerX, int16_t centerY, uint32_t nowMs) {
  constexpr uint16_t tomatoShadow = 0xD1E5;
  constexpr uint16_t tomatoHighlight = 0xFDCC;
  constexpr uint16_t leafDark = 0x2B85;
  constexpr uint16_t leafLight = 0x5E8A;
  constexpr uint16_t ink = TFT_BLACK;
  constexpr uint16_t bubble = 0xDFFF;

  const uint8_t breathPhase = (nowMs / 450) % 8;
  const int8_t bob = breathPhase < 4 ? breathPhase / 2 : -static_cast<int8_t>((breathPhase - 4) / 2);
  const uint8_t dreamPhase = (nowMs / 650) % 4;
  centerY += bob;
  const int16_t topY = centerY - 39;
  canvas_.fillEllipse(centerX, centerY + 5, 45, 39, tomatoShadow);
  canvas_.fillEllipse(centerX, centerY + 2, 43, 39, Config::FACE_COLOR);
  canvas_.fillCircle(centerX - 24, centerY + 6, 22, Config::FACE_COLOR);
  canvas_.fillCircle(centerX + 24, centerY + 6, 22, Config::FACE_COLOR);
  canvas_.fillCircle(centerX, centerY + 25, 19, Config::FACE_COLOR);
  canvas_.fillEllipse(centerX - 16, centerY - 16, 10, 5, tomatoHighlight);

  canvas_.fillRoundRect(centerX - 4, topY - 8, 8, 14, 4, leafDark);
  canvas_.fillTriangle(centerX, topY + 5, centerX - 9, topY - 15, centerX + 9, topY - 15, leafLight);
  canvas_.fillTriangle(centerX - 4, topY + 6, centerX - 27, topY - 7, centerX - 9, topY - 13, leafLight);
  canvas_.fillTriangle(centerX + 4, topY + 6, centerX + 27, topY - 7, centerX + 9, topY - 13, leafLight);
  canvas_.fillTriangle(centerX - 1, topY + 7, centerX - 19, topY + 7, centerX - 12, topY - 10, leafDark);
  canvas_.fillTriangle(centerX + 1, topY + 7, centerX + 19, topY + 7, centerX + 12, topY - 10, leafDark);

  canvas_.drawLine(centerX - 23, centerY - 6, centerX - 9, centerY - 6, ink);
  canvas_.drawLine(centerX + 9, centerY - 6, centerX + 23, centerY - 6, ink);
  canvas_.fillEllipse(centerX, centerY + 15, 4, 5 + (breathPhase % 2), ink);
  canvas_.fillCircle(centerX + 18, centerY + 10 - dreamPhase, 4 + (dreamPhase % 2), bubble);
  canvas_.drawCircle(centerX + 18, centerY + 10 - dreamPhase, 4 + (dreamPhase % 2), Config::MUTED_COLOR);
  canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(1);
  if (dreamPhase >= 1) canvas_.drawString("z", centerX + 38, centerY - 16);
  if (dreamPhase >= 2) canvas_.drawString("Z", centerX + 50, centerY - 26);
}

void FaceRenderer::drawEyes(Emotion emotion, bool blink, int16_t centerY) {
  const uint16_t ink = TFT_BLACK;
  if (blink || emotion == Emotion::SLEEPY) {
    canvas_.drawLine(125, centerY - 11, 145, centerY - 11, ink);
    canvas_.drawLine(175, centerY - 11, 195, centerY - 11, ink);
    return;
  }
  if (emotion == Emotion::HAPPY) {
    canvas_.drawArc(135, centerY - 6, 12, 9, 200, 340, ink);
    canvas_.drawArc(185, centerY - 6, 12, 9, 200, 340, ink);
  } else if (emotion == Emotion::FOCUSED) {
    canvas_.fillRoundRect(127, centerY - 15, 16, 10, 4, ink);
    canvas_.fillRoundRect(177, centerY - 15, 16, 10, 4, ink);
  } else {
    canvas_.fillCircle(135, centerY - 10, 7, ink);
    canvas_.fillCircle(185, centerY - 10, 7, ink);
  }
}

void FaceRenderer::drawMouth(Emotion emotion, int16_t centerY) {
  const uint16_t ink = TFT_BLACK;
  if (emotion == Emotion::HAPPY) {
    canvas_.fillArc(160, centerY + 12, 23, 8, 20, 160, ink);
  } else if (emotion == Emotion::FOCUSED) {
    canvas_.fillRoundRect(148, centerY + 16, 24, 4, 2, ink);
  } else if (emotion == Emotion::SLEEPY) {
    canvas_.fillCircle(160, centerY + 17, 5, ink);
  } else {
    canvas_.drawArc(160, centerY + 12, 15, 8, 20, 160, ink);
  }
}

void FaceRenderer::drawHome(uint32_t minutes, uint16_t completedToday) {
  canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(1);
  canvas_.drawString("TODAY", 42, 18);
  canvas_.setTextSize(2);
  canvas_.drawNumber(completedToday, 42, 38);
  canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(1);
  canvas_.drawString("SET", 283, 22);
  canvas_.drawRoundRect(258, 7, 50, 30, 8, Config::ACCENT_COLOR);
  canvas_.setTextSize(2);
  canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
  canvas_.drawString(String(minutes) + " min", 160, 195);
  canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(1);
  canvas_.drawTriangle(82, 195, 94, 187, 94, 203, Config::ACCENT_COLOR);
  canvas_.drawTriangle(238, 195, 226, 187, 226, 203, Config::ACCENT_COLOR);
}

void FaceRenderer::drawSleepy(uint32_t nowMs) {
  if (!sleepClockValid_ || static_cast<uint32_t>(nowMs - lastSleepClockReadMs_) >= 1000) {
    lastSleepClockReadMs_ = nowMs;
    auto dt = M5.Rtc.getDateTime();
    const bool validDate = dt.date.year >= 2024 && dt.date.month >= 1 && dt.date.month <= 12 &&
                           dt.date.date >= 1 &&
                           dt.date.date <= daysInMonth(dt.date.year, dt.date.month);
    const bool validTime = dt.time.hours < 24 && dt.time.minutes < 60 && dt.time.seconds < 60;
    uint16_t year = dt.date.year;
    uint8_t month = dt.date.month;
    uint8_t day = dt.date.date;
    uint8_t hour = dt.time.hours;
    uint8_t minute = dt.time.minutes;
    uint8_t second = dt.time.seconds;
    if (validDate && validTime) {
      if (Config::SLEEP_CLOCK_OFFSET_SECONDS > 0)
        applyPositiveSecondOffset(year, month, day, hour, minute, second,
                                  Config::SLEEP_CLOCK_OFFSET_SECONDS);
      if (Config::RTC_STORES_UTC) applyHourOffset(year, month, day, hour, 8);

      const uint32_t candidateDateKey = makeDateKey(year, month, day);
      const uint32_t candidateSecondOfDay =
          static_cast<uint32_t>(hour) * 3600UL + static_cast<uint32_t>(minute) * 60UL + second;
      const bool nearMidnight = candidateSecondOfDay <= 120 || candidateSecondOfDay >= 86280 ||
                                sleepSecondOfDay_ <= 120 || sleepSecondOfDay_ >= 86280;
      const bool dateLooksStable = !sleepClockValid_ || candidateDateKey == sleepDateKey_ || nearMidnight;
      const bool timeLooksStable = !sleepClockValid_ ||
                                   secondDistance(candidateSecondOfDay, sleepSecondOfDay_) <= 120 ||
                                   nearMidnight;

      if (dateLooksStable && timeLooksStable) {
        sleepDateKey_ = candidateDateKey;
        sleepSecondOfDay_ = candidateSecondOfDay;
        sleepClockValid_ = true;
        snprintf(sleepDateText_, sizeof(sleepDateText_), "%04u-%02u-%02u",
                 static_cast<unsigned>(year), static_cast<unsigned>(month),
                 static_cast<unsigned>(day));
        snprintf(sleepTimeText_, sizeof(sleepTimeText_), "%02u:%02u",
                 static_cast<unsigned>(hour), static_cast<unsigned>(minute));
      }
    }
  }

  canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(4);
  canvas_.drawString(sleepTimeText_, 160, 180);
  canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(2);
  canvas_.drawString(sleepDateText_, 160, 214);
}

void FaceRenderer::drawTimer(uint32_t remainingMs, uint8_t progress) {
  const uint32_t totalSeconds = (remainingMs + 999) / 1000;
  char text[12];
  snprintf(text, sizeof(text), "%02lu:%02lu", totalSeconds / 60, totalSeconds % 60);
  canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(3);
  canvas_.drawString(text, 160, 34);
  canvas_.setTextSize(1);
  canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
  canvas_.drawString("tap to cancel", 160, 230);
}

void FaceRenderer::drawSettings(uint8_t field, const Settings& settings) {
  canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(2);
  canvas_.setTextDatum(middle_center);
  canvas_.drawString("Settings", 160, 22);
  canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
  canvas_.setTextSize(1);
  canvas_.setTextDatum(middle_center);
  canvas_.drawString("BACK", 37, 22);
  canvas_.drawRoundRect(12, 7, 50, 30, 8, Config::ACCENT_COLOR);

  const char* labels[] = {"Volume", "Brightness", "Motion", "Light", "Music"};
  char volumeText[8];
  char brightnessText[8];
  snprintf(volumeText, sizeof(volumeText), "%u", settings.volume);
  snprintf(brightnessText, sizeof(brightnessText), "%u", settings.brightness);
  const char* values[] = {
      volumeText,
      brightnessText,
      settings.motionEnabled ? "ON" : "OFF",
      settings.lightEnabled ? "ON" : "OFF",
      settings.musicEnabled ? "ON" : "OFF"};
  const int16_t rowY[] = {62, 96, 130, 164, 198};

  canvas_.setTextSize(2);
  for (uint8_t i = 0; i < 5; ++i) {
    canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
    canvas_.setTextDatum(middle_left);
    canvas_.drawString(labels[i], 24, rowY[i]);

    canvas_.setTextColor(Config::MUTED_COLOR, Config::BG_COLOR);
    canvas_.setTextDatum(middle_center);
    canvas_.drawString("-", 190, rowY[i]);
    canvas_.drawString("+", 280, rowY[i]);

    canvas_.setTextColor(Config::TEXT_COLOR, Config::BG_COLOR);
    canvas_.setTextDatum(middle_right);
    canvas_.drawString(values[i], 252, rowY[i]);
  }
  canvas_.setTextDatum(middle_center);
}
