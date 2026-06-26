#pragma once

#include "AppTypes.h"
#include "FaceRenderer.h"
#include "LightController.h"
#include "MusicController.h"
#include "MotionController.h"
#include "SoundManager.h"
#include "StorageManager.h"
#include "TimeSyncManager.h"
#include "TimerManager.h"
#include "TouchController.h"

class AppController {
 public:
  void begin();
  void update(uint32_t nowMs);

 private:
  void enterState(AppState state, uint32_t nowMs);
  void handleTouch(TouchEvent event, uint32_t nowMs);
  void handleSettings(TouchEvent event);
  void render(uint32_t nowMs);
  uint32_t selectedDurationMs() const;
  Emotion emotionForState() const;

  AppState state_ = AppState::BOOT;
  Settings settings_;
  bool settingsOpen_ = false;
  uint8_t settingField_ = 0;
  uint32_t stateEnteredMs_ = 0;
  uint32_t lastInteractionMs_ = 0;
  uint32_t lastRenderMs_ = 0;
  uint32_t lastDateCheckMs_ = 0;

  TimerManager timer_;
  FaceRenderer face_;
  LightController light_;
  MusicController music_;
  MotionController motion_;
  SoundManager sound_;
  TouchController touch_;
  TimeSyncManager timeSync_;
  StorageManager storage_;
};
