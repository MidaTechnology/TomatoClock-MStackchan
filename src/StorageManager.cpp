#include "StorageManager.h"
#include "Config.h"

bool StorageManager::begin() {
  if (!prefs_.begin("pomodoro", false)) return false;
  statisticsDate_ = prefs_.getUInt("statsDate", 0);
  completedToday_ = prefs_.getUShort("today", 0);
  refreshDate();
  return true;
}

Settings StorageManager::loadSettings() {
  Settings s;
  s.durationMinutes = prefs_.getUChar("minutes", 0);
  s.volume = prefs_.getUChar("volume", 128);
  s.brightness = prefs_.getUChar("bright", 160);
  s.motionEnabled = prefs_.getBool("motion", true);
  s.lightEnabled = prefs_.getBool("light", true);
  s.musicEnabled = prefs_.getBool("music", true);
  if (s.durationMinutes < Config::DURATION_MIN_MINUTES ||
      s.durationMinutes > Config::DURATION_MAX_MINUTES ||
      s.durationMinutes % Config::DURATION_STEP_MINUTES != 0) {
    // Migrate the previous four-position duration index when present.
    constexpr uint8_t legacyMinutes[] = {5, 15, 30, 60};
    const uint8_t legacyIndex = prefs_.getUChar("duration", 255);
    s.durationMinutes = legacyIndex < 4 ? legacyMinutes[legacyIndex] : 25;
  }
  return s;
}

void StorageManager::saveSettings(const Settings& s) {
  prefs_.putUChar("minutes", s.durationMinutes);
  prefs_.putUChar("volume", s.volume);
  prefs_.putUChar("bright", s.brightness);
  prefs_.putBool("motion", s.motionEnabled);
  prefs_.putBool("light", s.lightEnabled);
  prefs_.putBool("music", s.musicEnabled);
}

uint32_t StorageManager::dateKey() const {
  auto dt = M5.Rtc.getDateTime();
  if (dt.date.year < 2024 || dt.date.month < 1 || dt.date.month > 12 ||
      dt.date.date < 1 || dt.date.date > 31) return 0;
  return static_cast<uint32_t>(dt.date.year) * 10000UL + dt.date.month * 100UL + dt.date.date;
}

void StorageManager::refreshDate() {
  const uint32_t today = dateKey();
  if (!today) return;
  if (statisticsDate_ != today) {
    statisticsDate_ = today;
    completedToday_ = 0;
    prefs_.putUInt("statsDate", statisticsDate_);
    prefs_.putUShort("today", completedToday_);
  }
}

void StorageManager::incrementToday() {
  refreshDate();
  if (completedToday_ < UINT16_MAX) ++completedToday_;
  prefs_.putUShort("today", completedToday_);
}
