#include "MusicController.h"
#include "Config.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <M5Unified.h>
#include <WiFi.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <AudioFileSourceBuffer.h>
#include <AudioFileSourceHTTPStream.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>

namespace {
constexpr uint8_t kMusicChannel = 1;
constexpr uint32_t kBufferBytes = 12 * 1024;
constexpr uint32_t kRetryDelayMs = 5000;
constexpr uint32_t kStreamOpenRetryDelayMs = 1000;
constexpr uint32_t kTaskIdleDelayMs = 20;
constexpr uint32_t kTaskActiveDelayMs = 2;
constexpr uint32_t kPlaylistHttpTimeoutMs = 5000;
constexpr uint8_t kPlaylistFetchAttempts = 2;

class AudioOutputM5Speaker : public AudioOutput {
 public:
  AudioOutputM5Speaker(m5::Speaker_Class* speaker, uint8_t channel, volatile bool* requested)
      : speaker_(speaker), channel_(channel), requested_(requested) {}

  bool begin() override {
    hertz = 44100;
    channels = 2;
    SetGain(1.0f);
    return true;
  }

  bool SetRate(int hz) override {
    if (hz > 0) hertz = hz;
    Serial.printf("[Music] sample rate=%u Hz\n", static_cast<unsigned>(hertz));
    return true;
  }

  bool SetChannels(int chan) override {
    channels = chan == 1 ? 1 : 2;
    Serial.printf("[Music] channels=%u\n", static_cast<unsigned>(channels));
    return true;
  }

  bool ConsumeSample(int16_t sample[2]) override {
    if (!*requested_) return false;
    if (bufferIndex_ + 2 > kTriBufferSize) flush();

    int16_t out[2] = {sample[0], sample[1]};
    MakeSampleStereo16(out);
    buffer_[bufferSlot_][bufferIndex_++] = Amplify(out[0]);
    buffer_[bufferSlot_][bufferIndex_++] = Amplify(out[1]);
    return true;
  }

  void flush() override {
    if (!bufferIndex_) return;
    if (!*requested_) {
      bufferIndex_ = 0;
      return;
    }
    speaker_->playRaw(buffer_[bufferSlot_], bufferIndex_, hertz, true, 1, channel_);
    bufferSlot_ = bufferSlot_ < 2 ? bufferSlot_ + 1 : 0;
    bufferIndex_ = 0;
    vTaskDelay(1);
  }

  bool stop() override {
    flush();
    speaker_->stop(channel_);
    for (uint8_t i = 0; i < 3; ++i) memset(buffer_[i], 0, sizeof(buffer_[i]));
    return true;
  }

 private:
  static constexpr size_t kTriBufferSize = 640;
  m5::Speaker_Class* speaker_;
  uint8_t channel_;
  volatile bool* requested_;
  int16_t buffer_[3][kTriBufferSize] = {};
  size_t bufferIndex_ = 0;
  uint8_t bufferSlot_ = 0;
};
}  // namespace

void MusicController::begin(uint8_t volume) {
  volume_ = volume;
  volumeDirty_ = true;
  if (!task_) {
    xTaskCreatePinnedToCore(taskEntry, "MusicTask", 8192, this, 1,
                            reinterpret_cast<TaskHandle_t*>(&task_), 1);
    Serial.println("[Music] background task started");
  }
}

void MusicController::setVolume(uint8_t volume) {
  volume_ = volume;
  volumeDirty_ = true;
  M5.Speaker.setVolume(volume_);
}

void MusicController::start() {
  if (requested_) return;
  stopRequested_ = false;
  requested_ = true;
  retryAtMs_ = 0;
  volumeDirty_ = true;
  Serial.println("[Music] start requested");
}

void MusicController::stop() {
  if (!requested_ && !decoder_ && !file_) return;
  requested_ = false;
  stopRequested_ = true;
  retryAtMs_ = 0;
  M5.Speaker.stop(kMusicChannel);
  Serial.println("[Music] stop requested");
}

void MusicController::update(uint32_t nowMs) {
  (void)nowMs;
}

void MusicController::taskEntry(void* arg) {
  static_cast<MusicController*>(arg)->taskLoop();
}

void MusicController::taskLoop() {
  while (true) {
    service(millis());
    vTaskDelay(pdMS_TO_TICKS(requested_ ? kTaskActiveDelayMs : kTaskIdleDelayMs));
  }
}

void MusicController::service(uint32_t nowMs) {
  if (volumeDirty_) {
    volumeDirty_ = false;
    M5.Speaker.setVolume(volume_);
  }

  if (stopRequested_ || !requested_) {
    stopRequested_ = false;
    if (decoder_ || file_ || output_) {
      closeStream();
      if (WiFi.status() == WL_CONNECTED) {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
      }
      Serial.println("[Music] stopped");
    }
    return;
  }

  if (!requested_) return;
  if (decoder_ && decoder_->isRunning()) {
    if (decoder_->loop()) return;
    Serial.println("[Music] stream ended; restarting");
    closeStream();
    retryAtMs_ = nowMs + 1000;
    return;
  }
  if (static_cast<int32_t>(nowMs - retryAtMs_) >= 0) {
    if (!openStream()) retryAtMs_ = nowMs + kStreamOpenRetryDelayMs;
  }
}

bool MusicController::connectWifi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  if (!Config::WIFI_SSID || !Config::WIFI_SSID[0]) {
    Serial.println("[Music] Wi-Fi SSID empty; skip music");
    return false;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(Config::WIFI_SSID, Config::WIFI_PASSWORD);
  const uint32_t startedMs = millis();
  while (requested_ && WiFi.status() != WL_CONNECTED &&
         static_cast<uint32_t>(millis() - startedMs) < Config::MUSIC_WIFI_CONNECT_TIMEOUT_MS) {
    delay(100);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[Music] Wi-Fi connect timeout");
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return false;
  }
  return true;
}

bool MusicController::parsePlaylist(const String& json) {
  playlistCount_ = 0;

  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, json);
  if (error) {
    Serial.printf("[Music] playlist JSON parse failed: %s\n", error.c_str());
    return false;
  }

  JsonArray urls = doc["music_urls"].as<JsonArray>();
  if (urls.isNull()) {
    Serial.println("[Music] playlist JSON missing music_urls");
    return false;
  }

  for (JsonVariant value : urls) {
    if (playlistCount_ >= kMaxPlaylistUrls) break;
    if (!value.is<const char*>()) continue;

    String url = value.as<const char*>();
    url.trim();
    if (url.startsWith("http://") || url.startsWith("https://")) {
      playlistUrls_[playlistCount_++] = url;
    }
  }

  Serial.printf("[Music] playlist urls=%u\n", static_cast<unsigned>(playlistCount_));
  return playlistCount_ > 0;
}

bool MusicController::fetchPlaylist() {
  if (playlistFetched_ && playlistCount_ > 0) return true;
  if (!connectWifi()) return false;
  if (!requested_) return false;

  for (uint8_t attempt = 0; requested_ && attempt < kPlaylistFetchAttempts; ++attempt) {
    HTTPClient http;
    http.setReuse(false);
    http.setTimeout(kPlaylistHttpTimeoutMs);
    if (!http.begin(Config::MUSIC_URL)) {
      Serial.println("[Music] playlist begin failed");
      http.end();
      vTaskDelay(pdMS_TO_TICKS(250));
      continue;
    }
    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
      Serial.printf("[Music] playlist HTTP code=%d attempt=%u\n",
                    code, static_cast<unsigned>(attempt + 1));
      http.end();
      vTaskDelay(pdMS_TO_TICKS(350));
      continue;
    }
    const String payload = http.getString();
    http.end();
    vTaskDelay(pdMS_TO_TICKS(120));

    playlistFetched_ = parsePlaylist(payload);
    if (playlistFetched_) return true;
  }

  if (playlistCount_ > 0) {
    Serial.println("[Music] playlist fetch failed; using cached urls");
    return true;
  }
  return false;
}

String MusicController::randomMusicUrl() const {
  if (playlistCount_ == 0) return String();
  const uint8_t index = static_cast<uint8_t>(esp_random() % playlistCount_);
  return playlistUrls_[index];
}

bool MusicController::openStream() {
  closeStream();
  if (!requested_) return false;
  if (!fetchPlaylist()) return false;
  if (!connectWifi()) return false;
  if (!requested_) return false;

  currentUrl_ = randomMusicUrl();
  if (!currentUrl_.length()) {
    Serial.println("[Music] playlist empty");
    return false;
  }
  vTaskDelay(pdMS_TO_TICKS(120));

  output_ = new AudioOutputM5Speaker(&M5.Speaker, kMusicChannel, &requested_);
  file_ = new AudioFileSourceHTTPStream(currentUrl_.c_str());
  file_->SetReconnect(2, 500);
  buffer_ = new AudioFileSourceBuffer(file_, kBufferBytes);
  decoder_ = new AudioGeneratorMP3();
  if (!output_ || !file_ || !buffer_ || !decoder_ || !decoder_->begin(buffer_, output_)) {
    Serial.printf("[Music] failed to open MP3 stream: %s\n", currentUrl_.c_str());
    closeStream();
    return false;
  }
  Serial.printf("[Music] playing MP3 stream: %s\n", currentUrl_.c_str());
  return true;
}

void MusicController::closeStream() {
  if (decoder_) {
    decoder_->stop();
    delete decoder_;
    decoder_ = nullptr;
  }
  if (buffer_) {
    delete buffer_;
    buffer_ = nullptr;
  }
  if (file_) {
    delete file_;
    file_ = nullptr;
  }
  if (output_) {
    output_->stop();
    delete output_;
    output_ = nullptr;
  }
}
