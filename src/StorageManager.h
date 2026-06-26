#pragma once

#include <M5Unified.h>
#include <Preferences.h>
#include "AppTypes.h"

class StorageManager {
 public:
  bool begin();
  Settings loadSettings();
  void saveSettings(const Settings& settings);
  uint16_t completedToday() const { return completedToday_; }
  void incrementToday();
  void refreshDate();

 private:
  uint32_t dateKey() const;
  Preferences prefs_;
  uint16_t completedToday_ = 0;
  uint32_t statisticsDate_ = 0;
};
