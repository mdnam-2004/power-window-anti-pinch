/**
 * @file hall_if.c
 * @brief ECU abstraction: glass position and speed.
 */
#include "hall_if.h"

static encoder_handle_t enc;

void HallIf_Init(TIM_HandleTypeDef *htim)
{
    Encoder_Init(&enc, htim);
}

void HallIf_Task1ms(void)
{
    Encoder_Update(&enc);
}

void HallIf_Task10ms(void)
{
    Encoder_CalcKinematics(&enc);
}

float HallIf_GetPositionMm(void)
{
    return enc.position_mm;
}

float HallIf_GetSpeedMmS(void)
{
    return enc.speed_mm_s;
}

int8_t HallIf_GetDirection(void)
{
    return enc.direction;
}

uint32_t HallIf_GetMsSinceEdge(void)
{
    return HAL_GetTick() - enc.last_edge_tick;
}

void HallIf_SetPositionMm(float pos_mm)
{
    Encoder_SetPositionMm(&enc, pos_mm);
}

void HallIf_RestartCheck(void)
{
    Encoder_ResetCheck(&enc);
}

encoder_error_t HallIf_GetFault(void)
{
    return enc.fault_code;
}

void HallIf_ClearFault(void)
{
    Encoder_ClearFault(&enc);
}

const encoder_handle_t *HallIf_GetHandle(void)
{
    return &enc;
}
