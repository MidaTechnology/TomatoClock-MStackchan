#include "AppController.h"
#include "Config.h"

void AppController::begin() {
  timeSync_.syncRtcFromNtp();
  storage_.begin();
  settings_ = storage_.loadSettings();
  face_.begin(settings_.brightness);
  light_.begin(settings_.lightEnabled);
  sound_.begin(settings_.volume);
  music_.begin(settings_.volume);
  motion_.begin(settings_.motionEnabled);
  const uint32_t nowMs = millis();
  lastInteractionMs_ = nowMs;
  enterState(AppState::IDLE, nowMs);
  render(nowMs);
}

uint32_t AppController::selectedDurationMs() const {
  const uint32_t value = settings_.durationMinutes;
  return value * (Config::FAST_TEST_MODE ? 1000UL : 60UL * 1000UL);
}

Emotion AppController::emotionForState() const {
  switch (state_) {
    case AppState::FOCUS: return Emotion::FOCUSED;
    case AppState::CELEBRATE: return Emotion::HAPPY;
    case AppState::SLEEPY: return Emotion::SLEEPY;
    default: return Emotion::IDLE;
  }
}

void AppController::enterState(AppState state, uint32_t nowMs) {
  const AppState previousState = state_;
  state_ = state;
  stateEnteredMs_ = nowMs;
  switch (state_) {
    case AppState::IDLE:
      music_.stop();
      light_.stop();
      face_.setBrightness(settings_.brightness);
      lastInteractionMs_ = nowMs;
      if (previousState != AppState::BOOT) motion_.center();
      break;
    case AppState::FOCUS:
      light_.stop();
      timer_.start(selectedDurationMs(), nowMs);
      sound_.playStart(nowMs);
      render(nowMs);
      lastRenderMs_ = nowMs;
      if (settings_.musicEnabled) music_.start();
      break;
    case AppState::CANCELLED:
      music_.stop();
      timer_.cancel();
      sound_.playCancel(nowMs);
      light_.play(LightEffect::SHAKE, nowMs);
      motion_.play(Motion::SHAKE, nowMs);
      break;
    case AppState::CELEBRATE:
      music_.stop();
      storage_.incrementToday();
      sound_.playComplete(nowMs);
      light_.play(LightEffect::CELEBRATE, nowMs);
      motion_.play(Motion::CELEBRATE, nowMs);
      break;
    case AppState::SLEEPY:
      music_.stop();
      settingsOpen_ = false;
      face_.setBrightness(max<uint8_t>(64, (static_cast<uint16_t>(settings_.brightness) * 4) / 5));
      motion_.center();
      light_.startSleepy(nowMs);
      break;
    default: break;
  }
}

void AppController::handleSettings(TouchEvent event) {
  int delta = 0;
  if (event == TouchEvent::LEFT) delta = -10;
  if (event == TouchEvent::RIGHT) delta = 10;
  if (event == TouchEvent::CENTER) return;
  if (event == TouchEvent::LONG_PRESS) {
    return;
  }
  if (event == TouchEvent::SETTINGS) {
    settingsOpen_ = false;
    storage_.saveSettings(settings_);
    return;
  }
  if (!delta) return;
  if (settingField_ == 0) {
    settings_.volume = constrain(static_cast<int>(settings_.volume) + delta, 0, 255);
    sound_.setVolume(settings_.volume);
    music_.setVolume(settings_.volume);
  } else if (settingField_ == 1) {
    settings_.brightness = constrain(static_cast<int>(settings_.brightness) + delta, 16, 255);
    face_.setBrightness(settings_.brightness);
  } else if (settingField_ == 2) {
    settings_.motionEnabled = delta > 0;
    motion_.setEnabled(settings_.motionEnabled);
  } else if (settingField_ == 3) {
    settings_.lightEnabled = delta > 0;
    light_.setEnabled(settings_.lightEnabled);
    if (settings_.lightEnabled && state_ == AppState::SLEEPY) light_.startSleepy(millis());
  } else {
    settings_.musicEnabled = delta > 0;
    if (!settings_.musicEnabled) music_.stop();
  }
  storage_.saveSettings(settings_);
}

void AppController::handleTouch(TouchEvent event, uint32_t nowMs) {
  if (event == TouchEvent::NONE) return;
  lastInteractionMs_ = nowMs;
  if (state_ == AppState::SLEEPY) {
    if (event == TouchEvent::WAKE) enterState(AppState::IDLE, nowMs);
    return;
  }
  if (settingsOpen_) {
    const uint8_t fieldHint = touch_.settingFieldHint();
    if (fieldHint < 5) settingField_ = fieldHint;
    handleSettings(event);
    return;
  }
  if (state_ == AppState::FOCUS) {
    enterState(AppState::CANCELLED, nowMs);
    return;
  }
  if (state_ == AppState::CELEBRATE || state_ == AppState::CANCELLED) {
    enterState(AppState::IDLE, nowMs);
    return;
  }
  if (state_ != AppState::IDLE) return;
  switch (event) {
    case TouchEvent::LEFT:
      settings_.durationMinutes = max(
          static_cast<int>(Config::DURATION_MIN_MINUTES),
          static_cast<int>(settings_.durationMinutes) - Config::DURATION_STEP_MINUTES);
      storage_.saveSettings(settings_);
      break;
    case TouchEvent::CENTER:
      enterState(AppState::FOCUS, nowMs);
      break;
    case TouchEvent::RIGHT:
      settings_.durationMinutes = min(
          static_cast<int>(Config::DURATION_MAX_MINUTES),
          static_cast<int>(settings_.durationMinutes) + Config::DURATION_STEP_MINUTES);
      storage_.saveSettings(settings_);
      break;
    case TouchEvent::SETTINGS:
      settingsOpen_ = true;
      settingField_ = 0;
      break;
    case TouchEvent::LONG_PRESS:
      enterState(AppState::SLEEPY, nowMs);
      break;
    default: break;
  }
}

void AppController::render(uint32_t nowMs) {
  const uint32_t remaining = timer_.remainingMs(nowMs);
  face_.render(state_, emotionForState(), nowMs, remaining,
               settings_.durationMinutes, storage_.completedToday(),
               timer_.progressPercent(nowMs), settingsOpen_, settingField_, settings_);
}

void AppController::update(uint32_t nowMs) {
  const TouchEvent event = touch_.update(nowMs, state_, settingsOpen_);
  handleTouch(event, nowMs);
  sound_.update(nowMs);
  light_.update(nowMs);
  motion_.update(nowMs);

  if (state_ == AppState::FOCUS && timer_.update(nowMs)) enterState(AppState::CELEBRATE, nowMs);
  if (state_ == AppState::CANCELLED && !motion_.isBusy() &&
      static_cast<uint32_t>(nowMs - stateEnteredMs_) >= Config::CANCELLED_MS)
    enterState(AppState::IDLE, nowMs);
  if (state_ == AppState::CELEBRATE &&
      static_cast<uint32_t>(nowMs - stateEnteredMs_) >= Config::CELEBRATE_MS)
    enterState(AppState::IDLE, nowMs);
  if (state_ == AppState::IDLE && !settingsOpen_ &&
      static_cast<uint32_t>(nowMs - lastInteractionMs_) >= Config::IDLE_SLEEP_MS)
    enterState(AppState::SLEEPY, nowMs);

  if (static_cast<uint32_t>(nowMs - lastDateCheckMs_) >= 60000) {
    storage_.refreshDate();
    lastDateCheckMs_ = nowMs;
  }
  if (static_cast<uint32_t>(nowMs - lastRenderMs_) >= Config::UI_REFRESH_MS) {
    render(nowMs);
    lastRenderMs_ = nowMs;
  }
  music_.update(nowMs);
}
