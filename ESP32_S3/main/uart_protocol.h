#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include <stdint.h>

/* Frame definitions - matching STM32 side */
#define FRAME_HEADER        0xAA
#define FRAME_TAIL          0x55
#define CMD_HEADER          0xBB

/* Data frame: STM32 -> ESP32 */
#define DATA_FRAME_LEN      7
#define DATA_IDX_HEADER     0
#define DATA_IDX_TEMP_H     1
#define DATA_IDX_TEMP_L     2
#define DATA_IDX_HUM_H      3
#define DATA_IDX_HUM_L      4
#define DATA_IDX_ITEM       5
#define DATA_IDX_CHECKSUM   6

/* Command frame: ESP32 -> STM32 */
#define CMD_FRAME_LEN       4
#define CMD_IDX_HEADER      0
#define CMD_IDX_LED         1
#define CMD_IDX_CHECKSUM    2

/* Received data structure */
typedef struct {
    float temperature;
    float humidity;
    uint8_t item_status;
    uint8_t data_valid;
} SensorData_t;

/* Function prototypes */
void uart_protocol_init(void);
uint8_t uart_get_sensor_data(SensorData_t *data);
void uart_send_led_cmd(uint8_t led_on);

#endif
