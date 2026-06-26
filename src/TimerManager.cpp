#include "TimerManager.h"

void TimerManager::start(uint32_t durationMs, uint32_t nowMs) {
  durationMs_ = durationMs;
  startedAtMs_ = nowMs;
  running_ = durationMs > 0;
}

void TimerManager::cancel() { running_ = false; }

bool TimerManager::update(uint32_t nowMs) {
  if (!running_ || static_cast<uint32_t>(nowMs - startedAtMs_) < durationMs_) return false;
  running_ = false;
  return true;
}

uint32_t TimerManager::remainingMs(uint32_t nowMs) const {
  if (!running_) return 0;
  const uint32_t elapsed = static_cast<uint32_t>(nowMs - startedAtMs_);
  return elapsed >= durationMs_ ? 0 : durationMs_ - elapsed;
}

uint8_t TimerManager::progressPercent(uint32_t nowMs) const {
  if (!durationMs_) return 0;
  const uint32_t left = remainingMs(nowMs);
  return static_cast<uint8_t>(((durationMs_ - left) * 100ULL) / durationMs_);
}

