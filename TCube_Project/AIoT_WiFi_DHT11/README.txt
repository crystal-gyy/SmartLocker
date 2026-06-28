====================================================
  物联网智能外卖暂存箱监测系统 - TCube工程
====================================================

=== 烧录前必须修改的地方 ===

1. WiFi名称和密码
   文件: Communication/emw3080/comm_emw3080.h
   搜索: WIFI_ACCOUNT / WIFI_PASSWORD
   改为你自己的WiFi

2. 按键GPIO引脚（如果与实际接线不同）
   文件: User/Inc/key.h
   默认: PB0

3. LED GPIO引脚（如果与实际板子不同）
   文件: User/Inc/led.h
   默认: PB2（如板载LED在PC13则改掉）

=== 工程说明 ===

TCube (STM32L476) 负责:
  - DHT11温湿度采集 (PC6)
  - 按键检测物品状态
  - LED远程控制
  - 通过USART3与ESP32-S3通信

ESP32-S3 负责:
  - WiFi联网
  - MQTT连接OneNET
  - OLED显示
  - 数据转发/命令转发

=== 通信协议 (USART3) ===

STM32 -> ESP32 (每5秒):
  AA + 温度 + 湿度 + 物品状态 + 校验 + 55

ESP32 -> STM32 (收到云端命令时):
  BB + LED指令(1开/0关) + 校验 + 55
