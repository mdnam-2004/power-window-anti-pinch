/**
 * @file button.h
 * @brief MCAL: debounced push buttons (active low, internal pull-up).
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

typedef enum {
    BTN_UP = 0,  /* PB9  - window up   */
    BTN_DOWN,    /* PC15 - window down */
    BTN_COUNT
} btn_id_t;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t debounce_cnt; /* Consecutive pressed samples */
    uint8_t is_pressed;   /* Debounced state */
    uint8_t flag;         /* Press edge, cleared on read */
} btn_config_t;

/** Sample all buttons; call every 5 ms (TIM3 ISR). */
void Button_Scan(void);

/** Returns 1 once per press edge. */
uint8_t Button_GetFlag(btn_id_t id);

/** Returns 1 while the button is held (debounced). */
uint8_t Button_IsHeld(btn_id_t id);

#endif /* BUTTON_H */
