#include "key.h"

static uint8_t last_key_state = KEY_RELEASED;

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = KEY_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY_GPIO_PORT, &GPIO_InitStruct);
    last_key_state = HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_GPIO_PIN);
}

uint8_t Key_Read(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_GPIO_PIN);
}

uint8_t Key_IsPressed(void)
{
    uint8_t current = Key_Read();
    uint8_t ret = 0;
    if (last_key_state == KEY_RELEASED && current == KEY_PRESSED)
    {
        ret = 1;
    }
    last_key_state = current;
    return ret;
}
