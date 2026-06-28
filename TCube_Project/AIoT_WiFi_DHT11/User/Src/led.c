#include "led.h"

static uint8_t led_state = LED_OFF;

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = LED_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);
    LED_Set(LED_OFF);
}

void LED_Set(uint8_t state)
{
    led_state = state;
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN,
                      state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void LED_Toggle(void)
{
    HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
    led_state = !led_state;
}

uint8_t LED_GetState(void)
{
    return led_state;
}
