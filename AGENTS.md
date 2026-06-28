# SmartLocker — Agent Instructions

IoT smart food delivery locker monitoring system. Student project, no CI/CD, no tests.

## Architecture

```
DHT11 → STM32L476 (TCube) ──UART──→ ESP32-S3 ──WiFi/HTTP──→ OneNET Cloud ←── Android App
                                     │
                               OLED SSD1306 (I2C)
```

- **firmware/stm32/**: STM32L476 (CubeMX + Keil MDK). Reads DHT11 temp/humidity on PC6, detects item via key (PB0), controls LED (PB2), sends data frame over USART3 → ESP32-S3.
- **firmware/esp32-s3/**: ESP-IDF v5 C project. Receives sensor data from STM32 via UART, uploads to OneNET via HTTP REST, polls cloud for LED commands, drives SSD1306 OLED via I2C. **This is the canonical ESP32 implementation.**
- **firmware/esp32-arduino/**: Earlier/alternative ESP32 implementation using Arduino framework + OneNET MQTT (PubSubClient). Likely outdated — the ESP-IDF version replaced it.
- **app/android/**: Android monitoring app (Java, Gradle 8.2.0, compileSdk 34, minSdk 26). OkHttp + Gson for OneNET REST API, MPAndroidChart for history graphs, ViewBinding.

## Build commands

| Component | Command | IDE/Toolchain |
|-----------|---------|---------------|
| ESP32-S3 (ESP-IDF) | `idf.py build` in `firmware/esp32-s3/` | ESP-IDF v5.x + `idf.py` |
| ESP32 (Arduino) | Open `SmartLocker.ino` | Arduino IDE or PlatformIO |
| STM32 (TCube) | Open `.ioc` or Keil project | STM32CubeIDE or Keil MDK-ARM |
| Android | `./gradlew assembleDebug` in `app/android/` | Android Studio |

**ESP32-S3 requires** the external `ssd1306` component (I2C OLED driver) and `cJSON` component. The `main/CMakeLists.txt` declares `REQUIRES driver nvs_flash esp_wifi esp_event esp_netif esp_http_client cJSON` but `ssd1306` is `#include`d directly — it must be installed as an ESP-IDF extra component.

**No single test command exists.** There are no unit tests, no CI, no build verification for any component.

## UART protocol (STM32 ↔ ESP32)

**STM32 → ESP32** (every 5 seconds, 7-byte frame):
```
AA | temp_H | temp_L | hum_H | hum_L | item_status | checksum
```
- Temperature: signed int16 × 0.1 (°C)
- Humidity: uint16 (%)
- Item status: 0=empty, 1=has item
- Checksum: XOR of bytes 1-5

**ESP32 → STM32** (on cloud command, 4-byte frame):
```
BB | led_cmd | checksum
```
- led_cmd: 0=lock, 1=unlock
- Checksum: XOR of payload

UART pins (both ESP32 variants): TX=GPIO17, RX=GPIO18, 115200 8N1.

## OneNET cloud platform

All components use the same OneNET credentials (hardcoded, not configurable):
- Product ID: `1CdH5mH3hN`
- Device name: `locker001`
- API Key: hardcoded in source

**ESP32-S3** uses HTTP REST API at `https://iot-api.heclouds.com`
**ESP32_Arduino** uses MQTT at `mqtts.heclouds.com:1883`
**Android** uses HTTP REST API (same endpoints as ESP32-S3)

OneNET 物模型 properties: `temp_value`, `humidity_value`, `item_status`, `led_status`, `led_control`.

## Gotchas

- **Hardcoded credentials everywhere.** WiFi SSID/password and OneNET API keys are baked into source files — no config files, no env vars, no build variants. Any deployment to different hardware/environment requires source edits.
- **Two ESP32 codebases exist.** `ESP32_S3/` (ESP-IDF + HTTP) is the canonical one. `ESP32_Arduino/` (Arduino + MQTT) is older. Do not merge or cross-reference them — they implement the same thing different ways.
- **ESP32_Arduino `.ino` is for ESP32-S3**, not an Arduino Uno. It uses `ESP.getChipModel()`, `Serial1` (hardware UART1), and the Arduino-ESP32 core.
- **TCube WiFi module confusion.** The TCube project has a `Communication/emw3080/` directory referencing a different WiFi module. Ignore it — the actual design uses ESP32-S3 as the WiFi bridge, not the TCube's own WiFi.
- **No external dependency management.** ESP32-S3 relies on manually installed ESP-IDF components (`ssd1306`). Android uses JitPack for MPAndroidChart (`settings.gradle`).
- **`usesCleartextTraffic=true`** in AndroidManifest — intentional for HTTP dev, but would fail Google Play review.
- **ESP32-S3 has unused `onenet_mqtt.c`/`.h`** in `main/` — these are dead code. `main.c` only uses `onenet_http.h`.

## File map

| Path | Purpose |
|------|---------|
| `firmware/esp32-s3/main/main.c` | ESP32-S3 entry point, main loop, WiFi init |
| `firmware/esp32-s3/main/uart_protocol.c` | UART frame parsing (STM32 ↔ ESP32) |
| `firmware/esp32-s3/main/onenet_http.c` | OneNET HTTP REST upload + cloud command polling |
| `firmware/esp32-s3/main/oled_display.c` | SSD1306 OLED via I2C |
| `firmware/esp32-s3/main/onenet_mqtt.c` | **DEAD CODE** — unused MQTT implementation |
| `firmware/esp32-arduino/SmartLocker.ino` | Arduino ESP32 sketch (MQTT-based, older) |
| `app/android/.../OneNETApiImpl.java` | Android OneNET REST client (OkHttp + Gson) |
| `app/android/.../MainActivity.java` | Main UI (auto-refresh, chart, lock buttons) |
| `firmware/stm32/README.txt` | **READ THIS FIRST** — hardware wiring, protocol spec |
