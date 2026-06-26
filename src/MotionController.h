#pragma once

#include <stdint.h>
#include "AppTypes.h"

class MotionController {
 public:
  struct Pose {
    int8_t panOffset;
    int8_t tiltOffset;
    uint16_t durationMs;
  };

  void begin(bool enabled);
  void setEnabled(bool enabled);
  bool isEnabled() const { return enabled_; }
  void play(Motion motion, uint32_t nowMs);
  void update(uint32_t nowMs);
  bool isBusy() const { return motion_ != Motion::NONE; }
  Motion current() const { return motion_; }
  void center();

 private:
  const Pose* sequenceFor(Motion motion, uint8_t& count) const;
  bool ensureActive();
  void setTarget(int pan, int tilt, uint16_t durationMs, uint32_t nowMs);
  void advance(uint32_t nowMs);
  void writePose(float pan, float tilt);

  Motion motion_ = Motion::NONE;
  const Pose* sequence_ = nullptr;
  uint8_t sequenceCount_ = 0;
  uint8_t poseIndex_ = 0;
  float pan_ = 90;
  float tilt_ = 90;
  float fromPan_ = 90;
  float fromTilt_ = 90;
  float targetPan_ = 90;
  float targetTilt_ = 90;
  uint32_t moveStartedMs_ = 0;
  uint16_t moveDurationMs_ = 1;
  uint32_t lastWriteMs_ = 0;
  bool activated_ = false;
  bool enabled_ = true;
};
