/**
 * @file hall_if.h
 * @brief ECU abstraction: glass position and speed from the Hall encoder.
 */
#ifndef HALL_IF_H
#define HALL_IF_H

#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "encoder.h"

void HallIf_Init(TIM_HandleTypeDef *htim);
void HallIf_Task1ms(void);
void HallIf_Task10ms(void);

float HallIf_GetPositionMm(void);       /* 0 = open, increases upwards */
float HallIf_GetSpeedMmS(void);         /* Signed, positive = up */
int8_t HallIf_GetDirection(void);       /* 1 up, -1 down, 0 stopped */
uint32_t HallIf_GetMsSinceEdge(void);   /* Time since the last encoder edge */
void HallIf_SetPositionMm(float pos_mm);
void HallIf_RestartCheck(void);
encoder_error_t HallIf_GetFault(void);
void HallIf_ClearFault(void);
const encoder_handle_t *HallIf_GetHandle(void);

#endif /* HALL_IF_H */
