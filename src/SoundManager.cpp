#include "SoundManager.h"

namespace {
const SoundManager::Note kStart[] = {{784, 100, 35}, {1047, 150, 0}};
const SoundManager::Note kComplete[] = {{659, 120, 35}, {784, 120, 35}, {1047, 240, 0}};
const SoundManager::Note kCancel[] = {{523, 100, 30}, {392, 160, 0}};
}

void SoundManager::begin(uint8_t volume) {
  M5.Speaker.setVolume(volume);
}

void SoundManager::setVolume(uint8_t volume) { M5.Speaker.setVolume(volume); }

void SoundManager::play(const Note* notes, uint8_t count, uint32_t nowMs) {
  notes_ = notes;
  noteCount_ = count;
  noteIndex_ = 0;
  nextNoteAtMs_ = nowMs;
}

void SoundManager::playStart(uint32_t nowMs) { play(kStart, sizeof(kStart) / sizeof(kStart[0]), nowMs); }
void SoundManager::playComplete(uint32_t nowMs) { play(kComplete, sizeof(kComplete) / sizeof(kComplete[0]), nowMs); }
void SoundManager::playCancel(uint32_t nowMs) { play(kCancel, sizeof(kCancel) / sizeof(kCancel[0]), nowMs); }

void SoundManager::update(uint32_t nowMs) {
  if (!notes_ || static_cast<int32_t>(nowMs - nextNoteAtMs_) < 0) return;
  if (noteIndex_ >= noteCount_) {
    notes_ = nullptr;
    return;
  }
  const Note& note = notes_[noteIndex_++];
  M5.Speaker.tone(note.frequency, note.durationMs);
  nextNoteAtMs_ = nowMs + note.durationMs + note.gapMs;
}

