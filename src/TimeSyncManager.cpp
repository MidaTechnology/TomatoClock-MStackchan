#include "TimeSyncManager.h"
#include "Config.h"

#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <time.h>

bool TimeSyncManager::syncRtcFromNtp() {
  if (!Config::WIFI_SSID || !Config::WIFI_SSID[0]) {
    Serial.println("[TimeSync] Wi-Fi SSID empty; skip NTP sync");
    return false;
  }

  Serial.println("[TimeSync] connecting Wi-Fi for NTP");
  WiFi.mode(WIFI_STA);
  WiFi.begin(Config::WIFI_SSID, Config::WIFI_PASSWORD);

  const uint32_t wifiStartedMs = millis();
  while (WiFi.status() != WL_CONNECTED &&
         static_cast<uint32_t>(millis() - wifiStartedMs) < Config::WIFI_CONNECT_TIMEOUT_MS) {
    delay(100);
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[TimeSync] Wi-Fi connect timeout; skip NTP sync");
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return false;
  }

  Serial.println("[TimeSync] Wi-Fi connected; requesting NTP time");
  if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
    // Reading the completed status resets it, so the next wait observes this
    // boot's fresh NTP sync instead of a previous valid system clock.
  }
  configTime(0, 0, Config::NTP_SERVER);

  const uint32_t ntpStartedMs = millis();
  bool synced = false;
  while (static_cast<uint32_t>(millis() - ntpStartedMs) < Config::NTP_SYNC_TIMEOUT_MS) {
    if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
      synced = true;
      break;
    }
    delay(100);
  }

  if (!synced) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    Serial.println("[TimeSync] NTP timeout; RTC unchanged");
    return false;
  }

  // The hardware RTC has no timezone metadata, so store UTC+8 wall-clock time
  // directly. The display can then read RTC fields as-is without per-frame
  // timezone conversion, avoiding UTC/UTC+8 flicker.
  time_t now = time(nullptr) + 1;
  while (time(nullptr) < now) delay(1);
  now += 8 * 60 * 60;
  tm beijing;
  gmtime_r(&now, &beijing);
  M5.Rtc.setDateTime(&beijing);
  Serial.printf("[TimeSync] RTC synced UTC+8 %04d-%02d-%02d %02d:%02d:%02d\n",
                beijing.tm_year + 1900, beijing.tm_mon + 1, beijing.tm_mday,
                beijing.tm_hour, beijing.tm_min, beijing.tm_sec);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  return true;
}
