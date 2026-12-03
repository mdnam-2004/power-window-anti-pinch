/**
 * @file button.c
 * @brief MCAL: debounced push buttons.
 */
#include "button.h"

#define DEBOUNCE_SAMPLES 5U /* 5 x 5 ms = 25 ms */

static btn_config_t btn_map[BTN_COUNT] = {
    {GPIOB, GPIO_PIN_9, 0, 0, 0},
    {GPIOC, GPIO_PIN_15, 0, 0, 0},
};

void Button_Scan(void)
{
    for (int i = 0; i < BTN_COUNT; i++) {
        btn_config_t *b = &btn_map[i];

        if (HAL_GPIO_ReadPin(b->port, b->pin) == GPIO_PIN_RESET) {
            if (b->debounce_cnt < DEBOUNCE_SAMPLES) {
                b->debounce_cnt++;
            }
            if (b->debounce_cnt == DEBOUNCE_SAMPLES && b->is_pressed == 0U) {
                b->is_pressed = 1U;
                b->flag = 1U;
            }
        } else {
            b->debounce_cnt = 0U;
            b->is_pressed = 0U;
        }
    }
}

uint8_t Button_IsHeld(btn_id_t id)
{
    if (id >= BTN_COUNT) {
        return 0U;
    }
    return btn_map[id].is_pressed;
}

uint8_t Button_GetFlag(btn_id_t id)
{
    if (id >= BTN_COUNT) {
        return 0U;
    }
    uint8_t ret = btn_map[id].flag;
    btn_map[id].flag = 0U;
    return ret;
}
