#ifndef __KEY_H
#define __KEY_H

#include "main.h"

/*
 * 按键引脚（模拟红外检测物品状态）
 * TODO: 根据实际接线确认GPIO
 */
#define KEY_GPIO_PORT       GPIOB
#define KEY_GPIO_PIN        GPIO_PIN_0

#define KEY_PRESSED         0
#define KEY_RELEASED        1

void Key_Init(void);
uint8_t Key_Read(void);
uint8_t Key_IsPressed(void);

#endif
