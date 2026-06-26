#include "MotionController.h"
#include "Config.h"
#include <Arduino.h>
#include <M5StackChan.h>

namespace {
const MotionController::Pose kShake[] = {
    {-24, 0, 320}, {24, 0, 420}, {-20, 0, 380}, {18, 0, 360}, {0, 0, 380}};
const MotionController::Pose kCelebrate[] = {
    {-16, -7, 240}, {16, 2, 300}, {-16, -7, 300}, {16, 2, 300}, {0, 0, 380}};
}  // namespace

void MotionController::begin(bool enabled) {
  M5StackChan.Motion.setAutoAngleSyncEnabled(false);
  activated_ = false;
  enabled_ = enabled;
  if (enabled_) {
    Serial.println("[Motion] enabled; centering at boot");
    center();
  } else {
    M5StackChan.Motion.setTorqueEnabled(false);
    Serial.println("[Motion] disabled by settings");
  }
}

bool MotionController::ensureActive() {
  if (!enabled_) return false;
  if (activated_) return true;
  M5StackChan.Motion.setTorqueEnabled(true);
  activated_ = true;
  return true;
}

void MotionController::setEnabled(bool enabled) {
  if (enabled_ == enabled) return;
  enabled_ = enabled;
  if (!enabled_) {
    motion_ = Motion::NONE;
    sequence_ = nullptr;
    if (activated_) {
      M5StackChan.Motion.stop();
      M5StackChan.Motion.setTorqueEnabled(false);
    }
    activated_ = false;
    Serial.println("[Motion] OFF");
  } else {
    Serial.println("[Motion] ON; waiting for next motion");
  }
}

void MotionController::center() {
  if (!ensureActive()) return;
  motion_ = Motion::NONE;
  sequence_ = nullptr;
  pan_ = targetPan_ = Config::PAN_CENTER_DEG;
  tilt_ = targetTilt_ = Config::TILT_CENTER_DEG;
  writePose(pan_, tilt_);
}

const MotionController::Pose* MotionController::sequenceFor(Motion motion, uint8_t& count) const {
  switch (motion) {
    case Motion::SHAKE: count = sizeof(kShake) / sizeof(kShake[0]); return kShake;
    case Motion::CELEBRATE: count = sizeof(kCelebrate) / sizeof(kCelebrate[0]); return kCelebrate;
    default: count = 0; return nullptr;
  }
}

void MotionController::play(Motion motion, uint32_t nowMs) {
  sequence_ = sequenceFor(motion, sequenceCount_);
  if (!sequence_ || !sequenceCount_) return;
  if (!ensureActive()) return;
  nowMs = millis();
  motion_ = motion;
  poseIndex_ = 0;
  advance(nowMs);
}

void MotionController::setTarget(int pan, int tilt, uint16_t durationMs, uint32_t nowMs) {
  fromPan_ = pan_;
  fromTilt_ = tilt_;
  targetPan_ = constrain(pan, Config::PAN_MIN_DEG, Config::PAN_MAX_DEG);
  targetTilt_ = constrain(tilt, Config::TILT_MIN_DEG, Config::TILT_MAX_DEG);
  moveStartedMs_ = nowMs;
  moveDurationMs_ = durationMs ? durationMs : 1;
}

void MotionController::advance(uint32_t nowMs) {
  if (poseIndex_ >= sequenceCount_) {
    Serial.printf("[Motion] complete=%u\n", static_cast<unsigned>(motion_));
    motion_ = Motion::NONE;
    sequence_ = nullptr;
    setTarget(Config::PAN_CENTER_DEG, Config::TILT_CENTER_DEG, 250, nowMs);
    return;
  }
  const Pose& pose = sequence_[poseIndex_++];
  setTarget(Config::PAN_CENTER_DEG + pose.panOffset,
            Config::TILT_CENTER_DEG + pose.tiltOffset, pose.durationMs, nowMs);
}

void MotionController::update(uint32_t nowMs) {
  if (!activated_) return;
  if (static_cast<uint32_t>(nowMs - lastWriteMs_) < 20) return;
  lastWriteMs_ = nowMs;
  const uint32_t elapsed = static_cast<uint32_t>(nowMs - moveStartedMs_);
  float t = elapsed >= moveDurationMs_ ? 1.0f : static_cast<float>(elapsed) / moveDurationMs_;
  t = t * t * (3.0f - 2.0f * t);
  pan_ = fromPan_ + (targetPan_ - fromPan_) * t;
  tilt_ = fromTilt_ + (targetTilt_ - fromTilt_) * t;
  writePose(pan_, tilt_);
  if (elapsed >= moveDurationMs_ && motion_ != Motion::NONE) advance(nowMs);
}

void MotionController::writePose(float pan, float tilt) {
  if (!activated_) return;
  const int panDeg = static_cast<int>(pan + 0.5f);
  const int tiltDeg = static_cast<int>(tilt + 0.5f);
  const int yaw = constrain((Config::PAN_CENTER_DEG - panDeg) * 10, -800, 800);
  // Piecewise mapping makes the physical neutral angle independently
  // adjustable without changing nod/breathe limits.
  const int clampedTilt = constrain(tiltDeg, Config::TILT_MIN_DEG, Config::TILT_MAX_DEG);
  const int pitch = clampedTilt <= Config::TILT_CENTER_DEG
      ? map(clampedTilt, Config::TILT_MIN_DEG, Config::TILT_CENTER_DEG,
            Config::STACKCHAN_PITCH_MIN, Config::STACKCHAN_PITCH_CENTER)
      : map(clampedTilt, Config::TILT_CENTER_DEG, Config::TILT_MAX_DEG,
            Config::STACKCHAN_PITCH_CENTER, Config::STACKCHAN_PITCH_MAX);
  M5StackChan.Motion.move(yaw, pitch, 500);
}
