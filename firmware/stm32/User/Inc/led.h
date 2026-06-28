#ifndef __LED_H
#define __LED_H

#include "main.h"

/*
 * TCube板 板载LED引脚
 * 根据实验手册和示例工程，板载LED通常接在PC13 或 PB2
 * TODO: 根据实际TCube原理图确认
 */
#define LED_GPIO_PORT       GPIOB
#define LED_GPIO_PIN        GPIO_PIN_2

#define LED_OFF             0
#define LED_ON              1

void LED_Init(void);
void LED_Set(uint8_t state);
void LED_Toggle(void);
uint8_t LED_GetState(void);

#endif
