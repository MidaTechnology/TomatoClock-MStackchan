#pragma once

#include <M5Unified.h>

class SoundManager {
 public:
  struct Note { uint16_t frequency; uint16_t durationMs; uint16_t gapMs; };

  void begin(uint8_t volume);
  void setVolume(uint8_t volume);
  void playStart(uint32_t nowMs);
  void playComplete(uint32_t nowMs);
  void playCancel(uint32_t nowMs);
  void update(uint32_t nowMs);
  bool isBusy() const { return notes_ != nullptr; }

 private:
  void play(const Note* notes, uint8_t count, uint32_t nowMs);
  const Note* notes_ = nullptr;
  uint8_t noteCount_ = 0;
  uint8_t noteIndex_ = 0;
  uint32_t nextNoteAtMs_ = 0;
};
