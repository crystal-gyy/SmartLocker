#include "uart_protocol.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "UART_PROTO";

/* UART configuration */
#define UART_PORT           UART_NUM_1
#define UART_TX_PIN         GPIO_NUM_17
#define UART_RX_PIN         GPIO_NUM_18
#define UART_BUF_SIZE       256
#define UART_QUEUE_LEN      10

static QueueHandle_t uart_queue;
static SensorData_t latest_data = {0};

void uart_protocol_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    /* Install UART driver */
    uart_driver_install(UART_PORT, UART_BUF_SIZE, UART_BUF_SIZE,
                        UART_QUEUE_LEN, &uart_queue, 0);
    uart_param_config(UART_PORT, &uart_config);
    uart_set_pin(UART_PORT, UART_TX_PIN, UART_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    ESP_LOGI(TAG, "UART initialized (TX:%d, RX:%d)", UART_TX_PIN, UART_RX_PIN);
}

/**
 * @brief  Parse data frame from STM32
 *         Frame: AA + temp_int16 + hum_uint16 + item_uint8 + checksum + 55
 */
static uint8_t parse_data_frame(uint8_t *buf, int len)
{
    uint8_t checksum = 0;
    int16_t temp_raw;
    uint16_t hum_raw;

    if (len < DATA_FRAME_LEN) return 0;
    if (buf[DATA_IDX_HEADER] != FRAME_HEADER) return 0;

    /* Verify checksum */
    for (int i = 1; i < DATA_FRAME_LEN - 1; i++)
    {
        checksum ^= buf[i];
    }
    if (checksum != buf[DATA_IDX_CHECKSUM]) return 0;

    /* Parse values */
    temp_raw = ((int16_t)buf[DATA_IDX_TEMP_H] << 8) | buf[DATA_IDX_TEMP_L];
    hum_raw = ((uint16_t)buf[DATA_IDX_HUM_H] << 8) | buf[DATA_IDX_HUM_L];

    latest_data.temperature = (float)temp_raw / 10.0f;
    latest_data.humidity = (float)hum_raw;
    latest_data.item_status = buf[DATA_IDX_ITEM];
    latest_data.data_valid = 1;

    return 1;
}

/**
 * @brief  Read and parse UART data from STM32
 * @param  data: pointer to store parsed sensor data
 * @retval 1: new data available, 0: no new data
 */
uint8_t uart_get_sensor_data(SensorData_t *data)
{
    uint8_t buf[DATA_FRAME_LEN];
    int len = uart_read_bytes(UART_PORT, buf, DATA_FRAME_LEN, 0);

    if (len > 0)
    {
        if (parse_data_frame(buf, len))
        {
            *data = latest_data;
            return 1;
        }
    }

    return 0;
}

/**
 * @brief  Send LED command to STM32
 *         Frame: BB + led_cmd + checksum + 55
 */
void uart_send_led_cmd(uint8_t led_on)
{
    uint8_t frame[CMD_FRAME_LEN];

    frame[CMD_IDX_HEADER] = CMD_HEADER;
    frame[CMD_IDX_LED] = led_on ? 1 : 0;
    frame[CMD_IDX_CHECKSUM] = frame[CMD_IDX_LED];  /* Simple XOR of payload */
    /* frame[CMD_IDX_TAIL] not needed - CMD_FRAME_LEN=4 ends at tail position */

    uart_write_bytes(UART_PORT, frame, CMD_FRAME_LEN);
    ESP_LOGI(TAG, "Sent LED cmd: %s", led_on ? "ON" : "OFF");
}
