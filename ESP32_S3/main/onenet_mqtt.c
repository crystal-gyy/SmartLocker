#include "onenet_mqtt.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "esp_log.h"
#include "mqtt_client.h"
#include "cJSON.h"

static const char *TAG = "ONENET_MQTT";

static esp_mqtt_client_handle_t mqtt_client = NULL;
static uint8_t pending_led_cmd = 0;
static uint8_t has_new_led_cmd = 0;

/* MQTT topic buffers */
static char property_post_topic[128];
static char property_set_topic[128];
static char property_post_reply_topic[128];

/* Forward declaration */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                                int32_t event_id, void *event_data);

/**
 * @brief  Start MQTT client and connect to OneNET
 */
void mqtt_app_start(void)
{
    /* Build topic strings */
    snprintf(property_post_topic, sizeof(property_post_topic),
             "$sys/%s/%s/thing/property/post",
             ONENET_PRODUCT_ID, ONENET_DEVICE_NAME);

    snprintf(property_set_topic, sizeof(property_set_topic),
             "$sys/%s/%s/thing/property/set",
             ONENET_PRODUCT_ID, ONENET_DEVICE_NAME);

    snprintf(property_post_reply_topic, sizeof(property_post_reply_topic),
             "$sys/%s/%s/thing/property/post/reply",
             ONENET_PRODUCT_ID, ONENET_DEVICE_NAME);

    /* ---- DEBUG: Print exact MQTT credentials being used ---- */
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "MQTT Connection Parameters:");
    ESP_LOGI(TAG, "  Broker URI : %s", ONENET_MQTT_URI);
    ESP_LOGI(TAG, "  Client ID  : %s", ONENET_DEVICE_NAME);
    ESP_LOGI(TAG, "  Username   : %s", ONENET_PRODUCT_ID);
    ESP_LOGI(TAG, "  Token len  : %zu bytes", strlen(ONENET_TOKEN));
    ESP_LOGI(TAG, "  Token(raw) : %s", ONENET_TOKEN);
    ESP_LOGI(TAG, "  Keepalive  : %d sec", ONENET_MQTT_KEEPALIVE);
    ESP_LOGI(TAG, "  TLS mode   : %s", ONENET_USE_TLS ? "YES" : "NO");
    ESP_LOGI(TAG, "  Post topic : %s", property_post_topic);
    ESP_LOGI(TAG, "  Set topic  : %s", property_set_topic);
    ESP_LOGI(TAG, "========================================");

    /* Print current system time (should be synced via SNTP) */
    time_t now;
    time(&now);
    ESP_LOGI(TAG, "  Sys time   : %lld (epoch)", (long long)now);
    if (now < 1000000000) {
        ESP_LOGW(TAG, "  WARNING: System time appears unsynced! "
                 "Token validation may fail.");
    }
    ESP_LOGI(TAG, "========================================");

    /* MQTT configuration */
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = ONENET_MQTT_URI,
        .credentials.client_id = ONENET_DEVICE_NAME,
        .credentials.username = ONENET_PRODUCT_ID,
        .credentials.authentication.password = ONENET_TOKEN,
        .session.keepalive = ONENET_MQTT_KEEPALIVE,
        .network.disable_auto_reconnect = false,
        .network.reconnect_timeout_ms = 5000,
#if ONENET_USE_TLS
        /* TLS: skip cert verification during development */
        .broker.verification.skip_cert_common_name_check = true,
#endif
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    if (mqtt_client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        return;
    }

    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID,
                                    mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt_client);

    ESP_LOGI(TAG, "MQTT client starting... waiting for connect event");
}

/**
 * @brief  Report sensor data to OneNET
 *         JSON format matching the物模型 definitions
 */
void mqtt_report_data(ReportData_t *data)
{
    if (mqtt_client == NULL) return;

    cJSON *root = cJSON_CreateObject();
    cJSON *params = cJSON_CreateObject();
    cJSON *id_obj = cJSON_CreateString("123");
    cJSON *version = cJSON_CreateString("1.0");

    /* Temperature */
    cJSON *temp = cJSON_CreateObject();
    cJSON_AddNumberToObject(temp, "value", data->temperature);
    cJSON_AddItemToObject(params, "temp_value", temp);

    /* Humidity */
    cJSON *hum = cJSON_CreateObject();
    cJSON_AddNumberToObject(hum, "value", data->humidity);
    cJSON_AddItemToObject(params, "humidity_value", hum);

    /* Item presence status */
    cJSON *item = cJSON_CreateObject();
    cJSON_AddNumberToObject(item, "value", data->item_status);
    cJSON_AddItemToObject(params, "item_status", item);

    /* LED status */
    cJSON *led = cJSON_CreateObject();
    cJSON_AddNumberToObject(led, "value", data->led_status);
    cJSON_AddItemToObject(params, "led_status", led);

    cJSON_AddItemToObject(root, "id", id_obj);
    cJSON_AddItemToObject(root, "version", version);
    cJSON_AddItemToObject(root, "params", params);

    char *json_str = cJSON_PrintUnformatted(root);
    if (json_str)
    {
        int msg_id = esp_mqtt_client_publish(mqtt_client,
                            property_post_topic, json_str, 0, 0, 0);
        ESP_LOGD(TAG, "Published msg_id=%d: %s", msg_id, json_str);
        free(json_str);
    }

    cJSON_Delete(root);
}

/**
 * @brief  Get latest LED command from cloud
 * @retval 0: no command, 1: turn on, 2: turn off
 */
uint8_t mqtt_get_led_cmd(void)
{
    if (has_new_led_cmd)
    {
        has_new_led_cmd = 0;
        return pending_led_cmd;
    }
    return 0;
}

void mqtt_clear_led_cmd(void)
{
    has_new_led_cmd = 0;
    pending_led_cmd = 0;
}

/**
 * @brief  MQTT event handler
 */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                                int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch (event->event_id)
    {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "=== MQTT CONNECTED to OneNET! ===");
            /* Subscribe to property set topic for downlink commands */
            esp_mqtt_client_subscribe(mqtt_client, property_set_topic, 0);
            ESP_LOGI(TAG, "Subscribed to: %s", property_set_topic);

            /* Also subscribe to post reply for confirmation */
            esp_mqtt_client_subscribe(mqtt_client,
                                      property_post_reply_topic, 0);
            ESP_LOGI(TAG, "Subscribed to: %s", property_post_reply_topic);
            break;

        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "MQTT disconnected, will auto-reconnect");
            break;

        case MQTT_EVENT_DATA:
        {
            char topic_buf[128] = {0};
            int topic_len = event->topic_len < sizeof(topic_buf) - 1
                            ? event->topic_len : sizeof(topic_buf) - 1;
            memcpy(topic_buf, event->topic, topic_len);

            ESP_LOGI(TAG, "Received: topic=%.*s, data=%.*s",
                     topic_len, event->topic,
                     event->data_len, event->data);

            /* Parse property set command */
            if (strstr(topic_buf, "property/set"))
            {
                cJSON *root = cJSON_Parse(event->data);
                if (root)
                {
                    cJSON *params = cJSON_GetObjectItem(root, "params");
                    if (params)
                    {
                        cJSON *led = cJSON_GetObjectItem(params, "led_control");
                        if (led && cJSON_IsNumber(led))
                        {
                            pending_led_cmd = (uint8_t)cJSON_GetNumberValue(led);
                            has_new_led_cmd = 1;
                            ESP_LOGI(TAG, "LED command: %d", pending_led_cmd);
                        }
                    }
                    cJSON_Delete(root);
                }
            }
            break;
        }

        case MQTT_EVENT_SUBSCRIBED:
            ESP_LOGI(TAG, "Subscribed successfully, msg_id=%d", event->msg_id);
            break;

        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT error occurred");
            if (event->error_handle) {
                ESP_LOGE(TAG, "  error_type=%d, connect_return_code=%d",
                         event->error_handle->error_type,
                         event->error_handle->connect_return_code);
            }
            break;

        case MQTT_EVENT_BEFORE_CONNECT:
            ESP_LOGI(TAG, "MQTT before connect (TCP established, sending CONNECT)");
            break;

        default:
            break;
    }
}
