/*
 * 物联网智能外卖暂存箱 - ESP32-S3 上位机
 * 先不上OLED，专注WiFi+MQTT+UART
 */

#include <WiFi.h>
#include <PubSubClient.h>

/* ========== OneNET 平台参数 ========== */
const char* PRODUCT_ID   = "1CdH5mH3hN";
const char* DEVICE_NAME  = "locker001";
const char* MQTT_PASSWORD = "8Uv/24+RxwHr6/fPUw19q+0PiQe370dHzRnB81uJZ7U=";

/* ========== WiFi 参数 ========== */
const char* WIFI_SSID     = "gyy";
const char* WIFI_PASSWORD = "1234567890";

/* ========== OneNET MQTT ========== */
const char* MQTT_BROKER = "mqtts.heclouds.com";
const int   MQTT_PORT   = 1883;
char post_topic[128];
char set_topic[128];

/* ========== 引脚（与STM32通信）========== */
#define UART_RX   18
#define UART_TX   17

/* ========== 对象 ========== */
WiFiClient espClient;
PubSubClient mqtt(espClient);

/* ========== 状态 ========== */
float temperature = 0;
float humidity    = 0;
int   item_status = 0;
int   led_status  = 0;
unsigned long lastReport = 0;

/* ========== MQTT回调 ========== */
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  payload[length] = 0;
  Serial.print("MQTT << ");
  Serial.println((char*)payload);

  char* p = strstr((char*)payload, "led_control");
  if (p) {
    p = strstr(p, "value");
    if (p) {
      p += 7;
      led_status = atoi(p);
      uint8_t cmd[4] = {0xBB, (uint8_t)(led_status ? 1 : 0), 0, 0x55};
      cmd[2] = cmd[1];
      Serial1.write(cmd, 4);
      Serial.print("LED cmd sent: ");
      Serial.println(led_status);
    }
  }
}

/* ========== 上报OneNET ========== */
void reportToOneNET() {
  char payload[256];
  snprintf(payload, sizeof(payload),
    "{\"id\":\"1\",\"version\":\"1.0\",\"params\":{"
    "\"temp_value\":{\"value\":%.1f},"
    "\"humidity_value\":{\"value\":%.0f},"
    "\"item_status\":{\"value\":%d},"
    "\"led_status\":{\"value\":%d}}}",
    temperature, humidity, item_status, led_status);

  if (mqtt.publish(post_topic, payload)) {
    Serial.println("MQTT publish OK");
  }
}

/* ========== 解析STM32数据帧 ========== */
void parseSTMFrame() {
  if (Serial1.available() < 7) return;

  uint8_t buf[7];
  int idx = 0;
  while (idx < 7 && Serial1.available()) {
    buf[idx++] = Serial1.read();
  }

  if (idx < 7) return;
  if (buf[0] != 0xAA) return;

  uint8_t cksum = 0;
  for (int i = 1; i < 6; i++) cksum ^= buf[i];
  if (cksum != buf[6]) return;

  temperature = (float)((int16_t)((buf[1] << 8) | buf[2])) / 10.0;
  humidity    = (float)((uint16_t)((buf[3] << 8) | buf[4]));
  item_status = buf[5];

  Serial.print("STM32 >> T=");
  Serial.print(temperature);
  Serial.print(" H=");
  Serial.print(humidity);
  Serial.print(" Item=");
  Serial.println(item_status);
}

/* ========== setup ========== */
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\nSmart Locker - ESP32-S3");
  Serial.print("Chip: ");
  Serial.println(ESP.getChipModel());
  delay(500);

  Serial.println("Step 1: UART init...");
  Serial1.begin(115200, SERIAL_8N1, UART_RX, UART_TX);
  Serial.println("Step 1 OK");

  Serial.println("Step 2: WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 60) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" OK");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.print(" FAIL (status=");
    Serial.print(WiFi.status());
    Serial.println(")");
    delay(1000);
    ESP.restart();
  }

  Serial.println("Step 3: MQTT setup...");
  snprintf(post_topic, sizeof(post_topic), "$sys/%s/%s/thing/property/post",
           PRODUCT_ID, DEVICE_NAME);
  snprintf(set_topic, sizeof(set_topic), "$sys/%s/%s/thing/property/set",
           PRODUCT_ID, DEVICE_NAME);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setKeepAlive(60);
  Serial.println("Setup done");
}

/* ========== loop ========== */
void loop() {
  if (!mqtt.connected()) {
    Serial.print("MQTT connecting... ");
    if (mqtt.connect(DEVICE_NAME, PRODUCT_ID, MQTT_PASSWORD)) {
      Serial.println("OK");
      mqtt.subscribe(set_topic);
      Serial.print("Subscribed: ");
      Serial.println(set_topic);
    } else {
      Serial.print("FAIL (rc=");
      Serial.print(mqtt.state());
      Serial.println(")");
      delay(3000);
    }
  }
  mqtt.loop();

  parseSTMFrame();

  if (millis() - lastReport >= 5000) {
    lastReport = millis();
    reportToOneNET();
  }
}
