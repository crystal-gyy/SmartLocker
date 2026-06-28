#ifndef ONENET_MQTT_H
#define ONENET_MQTT_H

#include <stdint.h>

/* ============================================================================
 * OneNET 平台凭据 — 修改这三项为你自己的值
 * ============================================================================ */
#define ONENET_PRODUCT_ID       "1CdH5mH3hN"
#define ONENET_DEVICE_NAME      "locker001"

/*
 * Token 生成 — 用OneNET官方工具: https://open.iot.10086.cn/doc/mqtt/book/manual/auth/tool.html
 *   参数: res = products/{pid}/devices/{device_name}  (复数!)
 *        et = 未来Unix时间戳(秒级)
 *        key = 设备密钥(Device Secret) ← 不是API Key!
 *        method = sha1 / md5 / sha256
 *
 * 工具输出的URL编码token直接填入下方（保持%2F %3D不变）。
 * GitHub大量可工作的ESP32代码都使用URL编码格式。
 */
#define ONENET_TOKEN \
    "version=2018-10-31&res=product%2F1CdH5mH3hN%2Fdevices%2Flocker001" \
    "&et=2687424000&method=md5&sign=zE0x6aMjlVufpMCzzOXnJw%3D%3D"

/* ============================================================================
 * MQTT Broker 配置 — OneNET有两个"新"平台，broker不同！
 * ============================================================================
 *
 * 平台选择: 0 = MQTT物联网套件 (新版)
 *          1 = OneNET Studio (物联网开放平台)
 *
 * 不确定是哪个？去OneNET控制台看你的产品在哪个分类下：
 *   - "MQTT物联网套件" → 选 0
 *   - "OneNET Studio" / "物联网开放平台" → 选 1
 */
#define ONENET_PLATFORM         0

/* --- 平台 0: MQTT物联网套件(新版) --- */
#define MQTT_SUITE_URI_PLAIN    "mqtt://mqtts.heclouds.com:1883"
#define MQTT_SUITE_URI_TLS      "mqtts://mqttstls.heclouds.com:8883"

/* --- 平台 1: OneNET Studio --- */
#define STUDIO_URI_PLAIN        "mqtt://studio-mqtt.heclouds.com:1883"
#define STUDIO_URI_TLS          "mqtts://studio-mqtts.heclouds.com:8883"

/*
 * TLS开关: 0=非加密, 1=TLS加密
 */
#define ONENET_USE_TLS          1

/* 自动选择URI */
#if ONENET_PLATFORM == 0
  #if ONENET_USE_TLS
    #define ONENET_MQTT_URI     MQTT_SUITE_URI_TLS
  #else
    #define ONENET_MQTT_URI     MQTT_SUITE_URI_PLAIN
  #endif
#elif ONENET_PLATFORM == 1
  #if ONENET_USE_TLS
    #define ONENET_MQTT_URI     STUDIO_URI_TLS
  #else
    #define ONENET_MQTT_URI     STUDIO_URI_PLAIN
  #endif
#else
  #error "Invalid ONENET_PLATFORM: must be 0 or 1"
#endif

/* MQTT 保活时间 (秒), 范围 10~1800 */
#define ONENET_MQTT_KEEPALIVE   120

/* ============================================================================
 * MQTT Topics (OneNET 物模型协议)
 * ============================================================================ */
/* 属性上报:    $sys/{pid}/{device}/thing/property/post */
/* 属性下发:    $sys/{pid}/{device}/thing/property/set      */
/* 上报响应:    $sys/{pid}/{device}/thing/property/post/reply */

/* ============================================================================
 * 数据结构
 * ============================================================================ */
typedef struct {
    float temperature;
    float humidity;
    uint8_t item_status;        /* 0=empty, 1=has item */
    uint8_t led_status;         /* 0=locked(LED off), 1=unlocked(LED on) */
} ReportData_t;

/* ============================================================================
 * 函数原型
 * ============================================================================ */
void mqtt_app_start(void);
void mqtt_report_data(ReportData_t *data);
uint8_t mqtt_get_led_cmd(void);
void mqtt_clear_led_cmd(void);

#endif /* ONENET_MQTT_H */
