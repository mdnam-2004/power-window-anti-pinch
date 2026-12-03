/**
 * @file motor.h
 * @brief MCAL: H-bridge PWM driver (BTS7960, TIM2 CH1 = up, CH2 = down).
 *
 * Duty changes are slew-rate limited by Motor_Update() to reduce inrush
 * current and mechanical shock. A direction change ramps down to zero first.
 */
#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

typedef enum {
    MOTOR_UP = 0,
    MOTOR_DOWN,
    MOTOR_STOP
} motor_dir_t;

void Motor_Init(void);

/** Request a direction and duty (0..100 %). Applied by Motor_Update(). */
void Motor_Control(motor_dir_t dir, uint8_t duty_pct);

/** Ramp step; call every 10 ms. */
void Motor_Update(void);

/** Immediate stop without ramp: both low-side switches on (dynamic brake). */
void Motor_EStop(void);

/** Currently applied direction and duty. */
motor_dir_t Motor_GetDir(void);
uint8_t Motor_GetDuty(void);

#endif /* MOTOR_H */
