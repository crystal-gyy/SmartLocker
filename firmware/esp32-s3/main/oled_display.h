#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <stdint.h>

void oled_init(void);
void oled_show_splash(void);
void oled_update(float temperature, float humidity,
                 uint8_t item_status, uint8_t led_status,
                 const char *wifi_status);

#endif
