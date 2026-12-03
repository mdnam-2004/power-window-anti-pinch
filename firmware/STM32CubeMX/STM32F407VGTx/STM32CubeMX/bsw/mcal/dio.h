/**
 * @file dio.h
 * @brief MCAL: digital outputs (status LEDs).
 */
#ifndef DIO_H
#define DIO_H

#include "stm32f4xx_hal.h"

typedef enum {
    DIO_LOW = 0,
    DIO_HIGH = 1
} dio_level_t;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} dio_config_t;

typedef enum {
    LED_0 = 0, /* PD15 (blue)   - moving down / fault blink */
    LED_1,     /* PD13 (orange) - moving up */
    LED_COUNT
} dio_led_t;

void Dio_Write(dio_led_t id, dio_level_t level);
void Dio_Toggle(dio_led_t id);

#endif /* DIO_H */
