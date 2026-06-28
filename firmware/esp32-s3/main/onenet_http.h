#ifndef ONENET_HTTP_H
#define ONENET_HTTP_H

#include <stdint.h>

/* ============================================================================
 * OneNET 三元组 + API Key（HTTP REST API方式，无需MQTT）
 * ============================================================================ */
#define ONENET_PRODUCT_ID       "1CdH5mH3hN"
#define ONENET_DEVICE_NAME      "locker001"
#define ONENET_API_KEY          "8Uv/24+RxwHr6/fPUw19q+0PiQe370dHzRnB81uJZ7U="

/* OneNET REST API endpoint */
#define ONENET_BASE_URL         "https://iot-api.heclouds.com"
#define ONENET_PROPERTY_URL     ONENET_BASE_URL \
    "/thingmodel/device-property/" ONENET_PRODUCT_ID "/" ONENET_DEVICE_NAME

/* ============================================================================
 * 数据结构
 * ============================================================================ */
typedef struct {
    float temperature;
    float humidity;
    uint8_t item_status;        /* 0=empty, 1=has item */
    uint8_t led_status;         /* 0=locked, 1=unlocked */
} ReportData_t;

/* ============================================================================
 * 函数原型
 * ============================================================================ */

/* 上报传感器数据到OneNET (HTTP POST) */
int onenet_report_data(ReportData_t *data);

/* 轮询OneNET获取云端LED控制命令 (HTTP GET) */
int onenet_get_led_cmd(uint8_t *led_cmd);

#endif /* ONENET_HTTP_H */
