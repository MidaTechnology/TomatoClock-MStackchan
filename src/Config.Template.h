#pragma once

#include <stdint.h>

namespace Config {

// Logical motion limits. The official StackChan BSP drives the two SCS0009
// serial bus servos on UART1 (TX=GPIO6, RX=GPIO7).
constexpr int PAN_MIN_DEG = 55;
constexpr int PAN_CENTER_DEG = 90;
constexpr int PAN_MAX_DEG = 125;
constexpr int TILT_MIN_DEG = 65;
constexpr int TILT_CENTER_DEG = 90;
constexpr int TILT_MAX_DEG = 110;

// StackChan BSP pitch units: 10 = 1 degree, larger values look upward.
// Lower this value if the default face position is still too high.
constexpr int STACKCHAN_PITCH_MIN = 50;
constexpr int STACKCHAN_PITCH_CENTER = 180;
constexpr int STACKCHAN_PITCH_MAX = 850;

constexpr uint8_t DURATION_MIN_MINUTES = 1;
constexpr uint8_t DURATION_MAX_MINUTES = 60;
constexpr uint8_t DURATION_STEP_MINUTES = 1;

// Turn this on while developing: minutes are interpreted as seconds.
constexpr bool FAST_TEST_MODE = false;

// CoreS3 RTC stores plain calendar fields without timezone metadata.
// This project stores UTC+8 wall-clock time in the RTC, including after NTP sync.
constexpr bool RTC_STORES_UTC = false;
// Optional NTP sync. Fill these two values to calibrate the RTC at boot.
constexpr const char* WIFI_SSID = "wifi name";
constexpr const char* WIFI_PASSWORD = "wifi password";
constexpr const char* NTP_SERVER = "pool.ntp.org";
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 10000;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 8000;
// JSON playlist URL. Expected shape:
// {"music_urls":["http://.../1.mp3","http://.../2.mp3"]}
constexpr const char* MUSIC_URL = "http://xxx.com/music.json";
constexpr uint32_t MUSIC_WIFI_CONNECT_TIMEOUT_MS = 8000;
// Visual correction for sleep clock display. Keep this at 0 when NTP is enabled.
// Positive values make the displayed time faster without changing the RTC value.
constexpr int16_t SLEEP_CLOCK_OFFSET_SECONDS = 0;

constexpr uint32_t UI_REFRESH_MS = 100;
constexpr uint32_t IDLE_SLEEP_MS = 30UL * 1000UL;
constexpr uint32_t CELEBRATE_MS = 5000;
constexpr uint32_t CANCELLED_MS = 1200;
constexpr uint32_t TOUCH_DEBOUNCE_MS = 45;
constexpr uint32_t LONG_PRESS_MS = 900;
constexpr uint32_t BLINK_MIN_MS = 2600;
constexpr uint32_t BLINK_MAX_MS = 6200;

constexpr uint16_t BG_COLOR = 0x10A3;
// Tomato #FF6347 converted to RGB565.
constexpr uint16_t FACE_COLOR = 0xFB08;
constexpr uint16_t ACCENT_COLOR = 0x5D7C;
constexpr uint16_t TEXT_COLOR = 0xFFFF;
constexpr uint16_t MUTED_COLOR = 0x9CF3;

}  // namespace Config
