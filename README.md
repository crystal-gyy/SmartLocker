# Smart Locker — 物联网智能外卖暂存箱监测系统 🛵📦

实时监测外卖暂存箱温度、湿度、物品状态，支持远程开锁/上锁控制。

## 系统架构

```
DHT11 → STM32L476 (TCube) ──UART──→ ESP32-S3 ──WiFi/HTTP──→ OneNET 云平台 ←── Android App
                                     │
                               OLED SSD1306 (I2C)
```

| 组件 | 路径 | 说明 |
|------|------|------|
| STM32 下位机 | `firmware/stm32/` | CubeMX + Keil，采集温湿度/按键，USART3 通信 |
| ESP32-S3 网关 | `firmware/esp32-s3/` | ESP-IDF，WiFi 联网，HTTP 上报 OneNET，OLED 显示 |
| ESP32 Arduino | `firmware/esp32-arduino/` | 旧版实现（Arduino + MQTT），已弃用 |
| Android App | `app/android/` | Java + Gradle，实时数据看板 + 历史曲线 + 远程控制 |

## 构建

```bash
# Android
cd app/android && ./gradlew assembleDebug

# ESP32-S3（需要 ESP-IDF v5.x）
cd firmware/esp32-s3 && idf.py build

# STM32 和 Arduino 版需用 IDE 打开项目
```

更多细节见 [AGENTS.md](AGENTS.md)。
