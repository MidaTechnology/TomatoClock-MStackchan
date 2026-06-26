#pragma once

#include <stdint.h>

class TimerManager {
 public:
  void start(uint32_t durationMs, uint32_t nowMs);
  void cancel();
  bool update(uint32_t nowMs);
  bool isRunning() const { return running_; }
  uint32_t remainingMs(uint32_t nowMs) const;
  uint32_t durationMs() const { return durationMs_; }
  uint8_t progressPercent(uint32_t nowMs) const;

 private:
  uint32_t startedAtMs_ = 0;
  uint32_t durationMs_ = 0;
  bool running_ = false;
};

