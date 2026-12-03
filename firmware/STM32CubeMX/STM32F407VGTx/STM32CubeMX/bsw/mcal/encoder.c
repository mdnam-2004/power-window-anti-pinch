/**
 * @file encoder.c
 * @brief MCAL: quadrature encoder counting and signal supervision.
 */
#include "encoder.h"
#include <math.h>
#include <stddef.h>

#define ENC_PIN_A GPIO_PIN_0
#define ENC_PIN_B GPIO_PIN_1
#define ENC_PORT  GPIOA

static void encoder_sample_levels(encoder_handle_t *enc)
{
    /* IDR reflects the pin level in alternate-function mode */
    uint32_t idr = ENC_PORT->IDR;
    enc->seen_a |= (uint8_t)((idr & ENC_PIN_A) ? 0x02U : 0x01U);
    enc->seen_b |= (uint8_t)((idr & ENC_PIN_B) ? 0x02U : 0x01U);
}

void Encoder_ResetCheck(encoder_handle_t *enc)
{
    if (enc == NULL) {
        return;
    }
    enc->activity = 0U;
    enc->net = 0;
    enc->seen_a = 0U;
    enc->seen_b = 0U;
}

void Encoder_Init(encoder_handle_t *enc, TIM_HandleTypeDef *htim)
{
    if (enc == NULL || htim == NULL) {
        return;
    }
    *enc = (encoder_handle_t){0};
    enc->htim = htim;
    HAL_TIM_Encoder_Start(htim, TIM_CHANNEL_ALL);
    enc->last_hw_cnt = __HAL_TIM_GET_COUNTER(htim);
    enc->last_speed_tick = HAL_GetTick();
    enc->last_edge_tick = enc->last_speed_tick;
    enc->fault_code = ENC_OK;
}

void Encoder_Update(encoder_handle_t *enc)
{
    if (enc == NULL || enc->htim == NULL) {
        return;
    }

    uint32_t cnt = __HAL_TIM_GET_COUNTER(enc->htim);
    int32_t delta = (int32_t)(cnt - enc->last_hw_cnt);
    if (enc->htim->Init.Period == 0xFFFFU) {
        delta = (int16_t)delta; /* 16-bit timer wrap-around */
    }
    enc->last_hw_cnt = cnt;

#if ENC_INVERT_DIR
    delta = -delta;
#endif

    encoder_sample_levels(enc);

    if (delta != 0) {
        enc->pulse_count += delta;
        enc->direction = (delta > 0) ? 1 : -1;
        enc->stop_timeout_cnt = ENC_STOP_TIMEOUT;
        enc->last_edge_tick = HAL_GetTick();
        enc->activity += (uint32_t)((delta > 0) ? delta : -delta);
        enc->net += delta;
    } else if (enc->stop_timeout_cnt > 0U) {
        enc->stop_timeout_cnt--;
    } else {
        enc->direction = 0;
    }

    /* Plausibility: real motion yields |net| close to activity */
    if (enc->activity >= ENC_CHECK_WINDOW) {
        uint32_t net_abs = (uint32_t)((enc->net >= 0) ? enc->net : -enc->net);
        if (net_abs < enc->activity / ENC_NET_MIN_DIV) {
            if (enc->seen_a != 0x03U) {
                enc->fault_code = ENC_ERR_A;
            } else if (enc->seen_b != 0x03U) {
                enc->fault_code = ENC_ERR_B;
            } else {
                enc->fault_code = ENC_ERR_PHASE;
            }
        }
        Encoder_ResetCheck(enc);
    }
}

void Encoder_CalcKinematics(encoder_handle_t *enc)
{
    if (enc == NULL) {
        return;
    }

    int32_t count = enc->pulse_count;
    enc->position_mm = (float)count / ENC_PULSES_PER_MM;

    float rev = (float)count / ENC_PULSES_PER_REV;
    enc->angle_deg = fmodf(rev * 360.0f, 360.0f);
    if (enc->angle_deg < 0.0f) {
        enc->angle_deg += 360.0f;
    }

    uint32_t now = HAL_GetTick();
    uint32_t dt_ms = now - enc->last_speed_tick;
    if (dt_ms == 0U) {
        return;
    }
    float raw = ((float)(count - enc->last_speed_count) / ENC_PULSES_PER_MM) * 1000.0f / (float)dt_ms;
    enc->speed_mm_s += ENC_SPEED_ALPHA * (raw - enc->speed_mm_s);
    enc->last_speed_count = count;
    enc->last_speed_tick = now;
}

void Encoder_SetPositionMm(encoder_handle_t *enc, float pos_mm)
{
    if (enc == NULL) {
        return;
    }
    int32_t count = (int32_t)lroundf(pos_mm * ENC_PULSES_PER_MM);
    enc->pulse_count = count;
    enc->last_speed_count = count;
    enc->position_mm = pos_mm;
}

void Encoder_ClearFault(encoder_handle_t *enc)
{
    if (enc == NULL) {
        return;
    }
    enc->fault_code = ENC_OK;
    Encoder_ResetCheck(enc);
}
