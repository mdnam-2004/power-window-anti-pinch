/**
 * @file motor.c
 * @brief MCAL: H-bridge PWM driver with soft start and safe reversal.
 */
#include "motor.h"

#define MOTOR_TIM      htim2
#define MOTOR_CH_UP    TIM_CHANNEL_1
#define MOTOR_CH_DOWN  TIM_CHANNEL_2

#define PWM_PERIOD_ARR 8399U /* 84 MHz / 8400 = 10 kHz */
#define DUTY_MAX       100U
#define DUTY_TO_CCR    84U   /* 1 % duty = 84 counts */
#define RAMP_STEP      2     /* % per Motor_Update() call */

extern TIM_HandleTypeDef MOTOR_TIM;

static uint8_t target_duty = 0U;
static uint8_t current_duty = 0U;
static motor_dir_t current_dir = MOTOR_STOP;
static motor_dir_t pending_dir = MOTOR_STOP;
static uint8_t pending_duty = 0U;

static void motor_apply(motor_dir_t dir, uint32_t ccr)
{
    switch (dir) {
    case MOTOR_UP:
        __HAL_TIM_SET_COMPARE(&MOTOR_TIM, MOTOR_CH_UP, ccr);
        __HAL_TIM_SET_COMPARE(&MOTOR_TIM, MOTOR_CH_DOWN, 0U);
        break;
    case MOTOR_DOWN:
        __HAL_TIM_SET_COMPARE(&MOTOR_TIM, MOTOR_CH_UP, 0U);
        __HAL_TIM_SET_COMPARE(&MOTOR_TIM, MOTOR_CH_DOWN, ccr);
        break;
    case MOTOR_STOP:
    default:
        __HAL_TIM_SET_COMPARE(&MOTOR_TIM, MOTOR_CH_UP, 0U);
        __HAL_TIM_SET_COMPARE(&MOTOR_TIM, MOTOR_CH_DOWN, 0U);
        break;
    }
}

void Motor_Init(void)
{
    HAL_TIM_PWM_Start(&MOTOR_TIM, MOTOR_CH_UP);
    HAL_TIM_PWM_Start(&MOTOR_TIM, MOTOR_CH_DOWN);
    motor_apply(MOTOR_STOP, 0U);
}

void Motor_Control(motor_dir_t dir, uint8_t duty_pct)
{
    if (duty_pct > DUTY_MAX) {
        duty_pct = DUTY_MAX;
    }

    if (dir == MOTOR_STOP || duty_pct == 0U) {
        target_duty = 0U;
        pending_dir = MOTOR_STOP;
        pending_duty = 0U;
        return;
    }

    /* Reversal while running: ramp to zero first, then apply the new direction */
    if (current_dir != MOTOR_STOP && dir != current_dir && current_duty > 0U) {
        pending_dir = dir;
        pending_duty = duty_pct;
        target_duty = 0U;
        return;
    }

    pending_dir = MOTOR_STOP;
    pending_duty = 0U;
    target_duty = duty_pct;
    current_dir = dir;
}

void Motor_Update(void)
{
    if (current_duty < target_duty) {
        current_duty = (uint8_t)((target_duty - current_duty > RAMP_STEP) ? current_duty + RAMP_STEP
                                                                          : target_duty);
    } else if (current_duty > target_duty) {
        /* Clamp so odd duty values cannot underflow */
        current_duty = (uint8_t)((current_duty - target_duty > RAMP_STEP) ? current_duty - RAMP_STEP
                                                                          : target_duty);
    }

    if (current_duty == 0U && pending_dir != MOTOR_STOP) {
        current_dir = pending_dir;
        target_duty = pending_duty;
        pending_dir = MOTOR_STOP;
        pending_duty = 0U;
    }
    if (target_duty == 0U && current_duty == 0U && pending_dir == MOTOR_STOP) {
        current_dir = MOTOR_STOP;
    }

    uint32_t ccr = (uint32_t)current_duty * DUTY_TO_CCR;
    if (ccr > PWM_PERIOD_ARR) {
        ccr = PWM_PERIOD_ARR;
    }
    motor_apply(current_dir, ccr);
}

void Motor_EStop(void)
{
    target_duty = 0U;
    current_duty = 0U;
    pending_dir = MOTOR_STOP;
    pending_duty = 0U;
    current_dir = MOTOR_STOP;
    motor_apply(MOTOR_STOP, 0U);
}

motor_dir_t Motor_GetDir(void)
{
    return current_dir;
}

uint8_t Motor_GetDuty(void)
{
    return current_duty;
}
