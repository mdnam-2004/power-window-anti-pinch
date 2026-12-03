/**
 * @file dio.c
 * @brief MCAL: digital outputs.
 */
#include "dio.h"

static const dio_config_t dio_map[LED_COUNT] = {
    {GPIOD, GPIO_PIN_15},
    {GPIOD, GPIO_PIN_13},
};

void Dio_Write(dio_led_t id, dio_level_t level)
{
    if (id >= LED_COUNT) {
        return;
    }
    HAL_GPIO_WritePin(dio_map[id].port, dio_map[id].pin,
                      (level == DIO_HIGH) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Dio_Toggle(dio_led_t id)
{
    if (id >= LED_COUNT) {
        return;
    }
    HAL_GPIO_TogglePin(dio_map[id].port, dio_map[id].pin);
}
