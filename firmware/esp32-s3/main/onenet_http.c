#include "onenet_http.h"
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_client.h"
#include "cJSON.h"

static const char *TAG = "ONENET_HTTP";

/*
 * HTTP事件回调 — 用于收集响应body
 */
typedef struct {
    char *buffer;
    int length;
    int capacity;
} http_response_t;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    http_response_t *resp = (http_response_t *)evt->user_data;

    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (resp->length + evt->data_len < resp->capacity) {
                memcpy(resp->buffer + resp->length, evt->data, evt->data_len);
                resp->length += evt->data_len;
                resp->buffer[resp->length] = '\0';
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

/**
 * @brief  上报传感器数据到OneNET (HTTP POST)
 *         POST /thingmodel/device-property/{pid}/{dev}
 *         Body: {"params":{"temp_value":{"value":25.5},...}}
 * @retval 0=成功, 非0=失败
 */
int onenet_report_data(ReportData_t *data)
{
    char response_buf[512] = {0};
    http_response_t resp = { .buffer = response_buf, .length = 0, .capacity = sizeof(response_buf) };

    /* Build JSON body */
    cJSON *root = cJSON_CreateObject();
    cJSON *params = cJSON_CreateObject();

    cJSON *temp = cJSON_CreateObject();
    cJSON_AddNumberToObject(temp, "value", data->temperature);
    cJSON_AddItemToObject(params, "temp_value", temp);

    cJSON *hum = cJSON_CreateObject();
    cJSON_AddNumberToObject(hum, "value", data->humidity);
    cJSON_AddItemToObject(params, "humidity_value", hum);

    cJSON *item = cJSON_CreateObject();
    cJSON_AddNumberToObject(item, "value", data->item_status);
    cJSON_AddItemToObject(params, "item_status", item);

    cJSON *led = cJSON_CreateObject();
    cJSON_AddNumberToObject(led, "value", data->led_status);
    cJSON_AddItemToObject(params, "led_status", led);

    cJSON_AddItemToObject(root, "params", params);

    char *json_str = cJSON_PrintUnformatted(root);
    if (!json_str) {
        cJSON_Delete(root);
        return -1;
    }

    esp_http_client_config_t config = {
        .url = ONENET_PROPERTY_URL,
        .method = HTTP_METHOD_POST,
        .event_handler = http_event_handler,
        .user_data = &resp,
        .skip_cert_common_name_check = true,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "Failed to init HTTP client");
        free(json_str);
        cJSON_Delete(root);
        return -1;
    }

    /* Set headers */
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Authorization", ONENET_API_KEY);

    /* Set body */
    esp_http_client_set_post_field(client, json_str, strlen(json_str));

    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);

    if (err == ESP_OK && status == 200) {
        ESP_LOGI(TAG, "Data uploaded OK (HTTP %d)", status);
    } else {
        ESP_LOGW(TAG, "Upload failed: err=%d, HTTP %d, resp=%s",
                 err, status, response_buf);
    }

    esp_http_client_cleanup(client);
    free(json_str);
    cJSON_Delete(root);

    return (err == ESP_OK && status == 200) ? 0 : -1;
}

/**
 * @brief  轮询OneNET获取LED控制状态 (HTTP GET)
 *         GET /thingmodel/device-property/{pid}/{dev}
 *         从响应JSON中提取 led_control 或 led_status 字段
 * @param  led_cmd: 输出, 0=上锁, 1=开锁
 * @retval 0=成功获取, 非0=失败
 */
int onenet_get_led_cmd(uint8_t *led_cmd)
{
    char response_buf[1024] = {0};
    http_response_t resp = { .buffer = response_buf, .length = 0, .capacity = sizeof(response_buf) };

    esp_http_client_config_t config = {
        .url = ONENET_PROPERTY_URL,
        .method = HTTP_METHOD_GET,
        .event_handler = http_event_handler,
        .user_data = &resp,
        .skip_cert_common_name_check = true,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "Failed to init HTTP client (GET)");
        return -1;
    }

    esp_http_client_set_header(client, "Authorization", ONENET_API_KEY);

    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);

    if (err != ESP_OK || status != 200) {
        ESP_LOGW(TAG, "GET failed: err=%d, HTTP %d", err, status);
        esp_http_client_cleanup(client);
        return -1;
    }

    /* Parse JSON response: find led_control value */
    cJSON *root = cJSON_Parse(response_buf);
    if (!root) {
        esp_http_client_cleanup(client);
        return -1;
    }

    cJSON *data_obj = cJSON_GetObjectItem(root, "data");
    if (data_obj) {
        /* Try led_control first (downlink command), then led_status */
        cJSON *led_ctl = cJSON_GetObjectItem(data_obj, "led_control");
        cJSON *led_val = led_ctl ? cJSON_GetObjectItem(led_ctl, "value") : NULL;

        if (led_val && cJSON_IsNumber(led_val)) {
            *led_cmd = (uint8_t)cJSON_GetNumberValue(led_val);
            ESP_LOGI(TAG, "Cloud LED cmd: %d", *led_cmd);
        } else {
            /* Fallback: read led_status (device-reported value) */
            cJSON *led_st = cJSON_GetObjectItem(data_obj, "led_status");
            cJSON *led_sv = led_st ? cJSON_GetObjectItem(led_st, "value") : NULL;
            *led_cmd = (led_sv && cJSON_IsNumber(led_sv))
                       ? (uint8_t)cJSON_GetNumberValue(led_sv) : 0;
        }
    }

    cJSON_Delete(root);
    esp_http_client_cleanup(client);
    return 0;
}
