/**
  ******************************************************************************
  * @file           : main.c (ESP32-S3)
 * @brief          : IoT Smart Food Delivery Locker Monitoring System
 *                   - UART receive from STM32 (temp, hum, item status)
 *                   - HTTP REST API report to OneNET (三元组 + API Key)
 *                   - HTTP轮询获取云端LED控制命令
 *                   - Forward LED commands to STM32 via UART
 *                   - OLED display
  ******************************************************************************
  */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_wifi.h"

#include "uart_protocol.h"
#include "onenet_http.h"
#include "oled_display.h"

static const char *TAG = "MAIN";

/* WiFi credentials */
#define WIFI_SSID           "gyy"
#define WIFI_PASSWORD       "1234567890"

static EventGroupHandle_t wifi_event_group;
#define WIFI_CONNECTED_BIT  BIT0

static char wifi_status[16] = "Disconnected";
static uint8_t current_led_state = 0;

/* Forward declarations */
static void wifi_init_sta(void);
static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                                int32_t event_id, void *event_data);
void app_main(void)
{
    /* Initialize NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Initialize network interface */
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* Initialize OLED */
    oled_init();
    oled_show_splash();
    vTaskDelay(pdMS_TO_TICKS(2000));

    /* Initialize UART (to STM32) */
    uart_protocol_init();

    /* Connect WiFi */
    wifi_init_sta();

    /* Wait for WiFi connection */
    ESP_LOGI(TAG, "Waiting for WiFi connection...");
    xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT,
                        pdFALSE, pdTRUE, portMAX_DELAY);
    strcpy(wifi_status, "Connected");
    ESP_LOGI(TAG, "WiFi connected! Starting main loop.");

    vTaskDelay(pdMS_TO_TICKS(1000));   /* Let network settle */

    SensorData_t sensor;
    ReportData_t report;
    uint32_t last_report_tick = 0;
    uint32_t last_cmd_poll_tick = 0;
    uint32_t last_oled_tick = 0;
    uint8_t led_cmd = 0;

    ESP_LOGI(TAG, "System ready. Entering main loop.");

    /* Main loop */
    while (1)
    {
        uint32_t now = xTaskGetTickCount();

        /* --- Read sensor data from STM32 --- */
        if (uart_get_sensor_data(&sensor))
        {
            ESP_LOGI(TAG, "STM32 data: Temp=%.1f, Hum=%.0f, Item=%s",
                     sensor.temperature, sensor.humidity,
                     sensor.item_status ? "INSIDE" : "EMPTY");
        }

        /* --- Report data to OneNET via HTTP (every 5 seconds) --- */
        if (now - last_report_tick >= pdMS_TO_TICKS(5000))
        {
            last_report_tick = now;

            if (sensor.data_valid)
            {
                report.temperature = sensor.temperature;
                report.humidity = sensor.humidity;
                report.item_status = sensor.item_status;
            }
            report.led_status = current_led_state;

            onenet_report_data(&report);
        }

        /* --- Poll OneNET for LED command (every 3 seconds) --- */
        if (now - last_cmd_poll_tick >= pdMS_TO_TICKS(3000))
        {
            last_cmd_poll_tick = now;

            if (onenet_get_led_cmd(&led_cmd) == 0 && led_cmd != current_led_state)
            {
                current_led_state = led_cmd;
                uart_send_led_cmd(current_led_state);
                ESP_LOGI(TAG, "Cloud cmd: LED %s → STM32",
                         current_led_state ? "ON" : "OFF");
            }
        }

        /* --- Update OLED display (every 2 seconds) --- */
        if (now - last_oled_tick >= pdMS_TO_TICKS(2000))
        {
            last_oled_tick = now;

            if (sensor.data_valid)
            {
                oled_update(sensor.temperature, sensor.humidity,
                            sensor.item_status, current_led_state,
                            wifi_status);
            }
            else
            {
                oled_update(0, 0, 0, current_led_state, wifi_status);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));   /* 100ms loop */
    }
}

/**
 * @brief  Initialize WiFi in station mode
 */
static void wifi_init_sta(void)
{
    wifi_event_group = xEventGroupCreate();

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                        ESP_EVENT_ANY_ID, &wifi_event_handler,
                        NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                        IP_EVENT_STA_GOT_IP, &wifi_event_handler,
                        NULL, &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Connecting to WiFi: %s...", WIFI_SSID);
}

/**
 * @brief  WiFi event handler
 */
static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                                int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGI(TAG, "WiFi disconnected, reconnecting...");
        strcpy(wifi_status, "Reconn...");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        strcpy(wifi_status, "Connected");
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    }
}
