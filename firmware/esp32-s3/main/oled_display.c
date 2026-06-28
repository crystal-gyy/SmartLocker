#include "oled_display.h"
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "driver/i2c.h"
#include "ssd1306.h"       /* Assuming ESP32-S3 board has SSD1306 OLED */

static const char *TAG = "OLED";

/* I2C configuration for OLED */
#define OLED_I2C_PORT       I2C_NUM_0
#define OLED_I2C_SDA        GPIO_NUM_21
#define OLED_I2C_SCL        GPIO_NUM_22
#define OLED_I2C_FREQ       400000

static SSD1306_t dev;

void oled_init(void)
{
    i2c_config_t i2c_config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = OLED_I2C_SDA,
        .scl_io_num = OLED_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = OLED_I2C_FREQ,
    };

    i2c_param_config(OLED_I2C_PORT, &i2c_config);
    i2c_driver_install(OLED_I2C_PORT, I2C_MODE_MASTER, 0, 0, 0);

    dev._address = 0x3C;
    dev._flip = false;
    ssd1306_init(&dev, 128, 64);
    ssd1306_clear_screen(&dev, false);

    ESP_LOGI(TAG, "OLED initialized");
}

void oled_show_splash(void)
{
    ssd1306_clear_screen(&dev, false);
    ssd1306_display_text(&dev, 0, "Smart Locker", 12, false);
    ssd1306_display_text(&dev, 2, "IoT Monitoring", 14, false);
    ssd1306_display_text(&dev, 4, "System Ready", 12, false);
}

void oled_update(float temperature, float humidity,
                 uint8_t item_status, uint8_t led_status,
                 const char *wifi_status)
{
    char line[22];

    ssd1306_clear_screen(&dev, false);

    /* Line 0: WiFi status */
    snprintf(line, sizeof(line), "WiFi: %s", wifi_status);
    ssd1306_display_text(&dev, 0, line, strlen(line), false);

    /* Line 2: Temperature */
    snprintf(line, sizeof(line), "Temp: %.1f C", temperature);
    ssd1306_display_text(&dev, 2, line, strlen(line), false);

    /* Line 3: Humidity */
    snprintf(line, sizeof(line), "Hum:  %.0f %%", humidity);
    ssd1306_display_text(&dev, 3, line, strlen(line), false);

    /* Line 5: Item status */
    snprintf(line, sizeof(line), "Item: %s",
             item_status ? "INSIDE" : "EMPTY");
    ssd1306_display_text(&dev, 5, line, strlen(line), false);

    /* Line 6: LED status */
    snprintf(line, sizeof(line), "Lock: %s",
             led_status ? "OPEN" : "LOCKED");
    ssd1306_display_text(&dev, 6, line, strlen(line), false);
}
