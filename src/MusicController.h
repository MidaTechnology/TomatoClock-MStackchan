#pragma once

#include <Arduino.h>
#include <stdint.h>

class AudioFileSourceHTTPStream;
class AudioFileSourceBuffer;
class AudioGeneratorMP3;
class AudioOutput;

class MusicController {
 public:
  void begin(uint8_t volume);
  void setVolume(uint8_t volume);
  void start();
  void stop();
  void update(uint32_t nowMs);
  bool isPlaying() const { return requested_; }

 private:
  static void taskEntry(void* arg);
  void taskLoop();
  void service(uint32_t nowMs);
  bool connectWifi();
  bool fetchPlaylist();
  bool parsePlaylist(const String& json);
  String randomMusicUrl() const;
  bool openStream();
  void closeStream();

  static constexpr uint8_t kMaxPlaylistUrls = 8;

  AudioFileSourceHTTPStream* file_ = nullptr;
  AudioFileSourceBuffer* buffer_ = nullptr;
  AudioGeneratorMP3* decoder_ = nullptr;
  AudioOutput* output_ = nullptr;
  String playlistUrls_[kMaxPlaylistUrls];
  String currentUrl_;
  uint32_t retryAtMs_ = 0;
  void* task_ = nullptr;
  uint8_t playlistCount_ = 0;
  bool playlistFetched_ = false;
  volatile uint8_t volume_ = 128;
  volatile bool requested_ = false;
  volatile bool stopRequested_ = false;
  volatile bool volumeDirty_ = false;
};
