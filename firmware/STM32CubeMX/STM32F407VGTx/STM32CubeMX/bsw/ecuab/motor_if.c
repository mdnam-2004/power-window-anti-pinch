/**
 * @file motor_if.c
 * @brief ECU abstraction: window motor.
 */
#include "motor_if.h"
#include "motor.h"
#include "stm32f4xx_hal.h"

static motor_if_dir_t cmd_dir = MOTOR_IF_STOP;
static uint8_t cmd_duty = 0U;
static uint32_t run_start_tick = 0U;
static uint32_t stop_tick = 0U;

void MotorIf_Init(void)
{
    Motor_Init();
    cmd_dir = MOTOR_IF_STOP;
    stop_tick = HAL_GetTick();
}

void MotorIf_Run(motor_if_dir_t dir, uint8_t duty_pct)
{
    if (dir == MOTOR_IF_STOP || duty_pct == 0U) {
        MotorIf_Stop();
        return;
    }
    if (dir != cmd_dir) {
        run_start_tick = HAL_GetTick();
    }
    cmd_dir = dir;
    cmd_duty = duty_pct;
    Motor_Control((dir == MOTOR_IF_UP) ? MOTOR_UP : MOTOR_DOWN, duty_pct);
}

void MotorIf_Stop(void)
{
    if (cmd_dir != MOTOR_IF_STOP) {
        stop_tick = HAL_GetTick();
    }
    cmd_dir = MOTOR_IF_STOP;
    cmd_duty = 0U;
    Motor_Control(MOTOR_STOP, 0U);
}

void MotorIf_Brake(void)
{
    if (cmd_dir != MOTOR_IF_STOP) {
        stop_tick = HAL_GetTick();
    }
    cmd_dir = MOTOR_IF_STOP;
    cmd_duty = 0U;
    Motor_EStop();
}

void MotorIf_Task10ms(void)
{
    Motor_Update();
}

motor_if_dir_t MotorIf_GetDir(void)
{
    return cmd_dir;
}

uint8_t MotorIf_IsDriven(void)
{
    return (uint8_t)(Motor_GetDuty() > 0U);
}

uint8_t MotorIf_IsRampDone(void)
{
    return (uint8_t)(cmd_dir != MOTOR_IF_STOP && Motor_GetDuty() >= cmd_duty);
}

uint32_t MotorIf_GetRunTimeMs(void)
{
    return (cmd_dir == MOTOR_IF_STOP) ? 0U : (HAL_GetTick() - run_start_tick);
}

uint32_t MotorIf_GetStoppedTimeMs(void)
{
    return (cmd_dir != MOTOR_IF_STOP || MotorIf_IsDriven()) ? 0U : (HAL_GetTick() - stop_tick);
}
