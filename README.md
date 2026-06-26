# Stackchan CoreS3 Pomodoro Pet

Arduino IDE firmware for an M5Stack CoreS3 mounted in a two-servo Stackchan body. It follows the supplied development plan: four focus lengths, a non-blocking timer, four expressions, safe motion sequences, distinct sounds, touch interaction, sleep mode, and persistent daily statistics.

## Hardware

- M5Stack CoreS3
- Stackchan two-servo mechanism
- Official StackChan SCS0009 serial bus servos (UART1 TX GPIO 6 / RX GPIO 7)

The conservative logical motion limits are in `StackchanPomodoro/Config.h`. Servo bus initialization, VM power enable and factory zero positions are handled by the official StackChan BSP.

The neutral head height is controlled by `STACKCHAN_PITCH_CENTER` in `Config.h`. Smaller values lower the face; adjust it in small steps of 20-30 units (2-3 degrees).

## Arduino IDE setup

1. Install Espressif's `esp32` board package.
2. Install `M5Unified`, `IRremoteESP8266`, `M5Unit-NFC` and `ESP8266Audio` from Library Manager.
3. Download the official [StackChan-BSP ZIP](https://github.com/m5stack/StackChan-BSP/archive/refs/heads/main.zip), then choose **Sketch > Include Library > Add .ZIP Library...** in Arduino IDE.
4. Open `StackchanPomodoro/StackchanPomodoro.ino`.
5. Select `M5Stack-CoreS3` (or the matching CoreS3 board entry), enable PSRAM if the board menu exposes it, and upload.

Wi-Fi is optional. By default the firmware stays offline and uses the CoreS3 RTC for the date/time plus ESP32 Preferences/NVS for settings and today's completed count. To calibrate the RTC at boot with NTP, fill `WIFI_SSID` and `WIFI_PASSWORD` in `StackchanPomodoro/Config.h`. When NTP succeeds, the RTC is written as UTC+8 wall-clock time because the CoreS3 RTC has no timezone metadata.

When Music is enabled in Settings, focus mode streams a random MP3 from the JSON playlist configured by `MUSIC_URL` in `Config.h`.

## Touch controls

On the home screen:

- Left arrow: decrease the duration by 5 minutes, down to 5 minutes
- Tomato face: start focus
- Right arrow: increase the duration by 5 minutes, up to 60 minutes
- Top-right Settings button: open volume, brightness, Motion, Light and Music settings
- Long press: enter sleep mode

During focus, a tap cancels without increasing the daily count. In settings, use each row's `-`/`+` controls to adjust the value or turn Motion/Light/Music off/on, and the top-left Back button closes settings. Touching the sleeping pet wakes it.

## Development mode and safety

Set `FAST_TEST_MODE` in `Config.h` to `true` to interpret the four minute values as seconds. Restore it to `false` for normal use.

The timer, sound queue, touch logic and servo sequences are all advanced from `loop()` without long blocking delays. Only the one-millisecond cooperative yield remains. Settings are written only when changed, and the daily counter only on normal completion or a date rollover.

Run the hardware-independent timer checks from the repository root:

```sh
sh tests/run_host_tests.sh
```

## Acceptance run

Before daily use, test all durations in fast mode, cancel a session, complete a session, reboot after changing settings, simulate an RTC date change, repeat each motion at least 20 times, and leave the device running for four hours while watching servo temperature and supply stability.
