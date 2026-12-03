/**
 * @file encoder.h
 * @brief MCAL: quadrature Hall encoder on a timer in encoder mode (x4).
 *
 * GA25-370 gear motor: 11 PPR Hall encoder, 1:45 gearbox, TIM5 CH1/CH2 on PA0/PA1.
 * Besides counting, the driver supervises the signal: a dead phase makes the
 * x4 counter dither back and forth (high edge activity, near-zero net travel),
 * which is detected and attributed to the stuck pin.
 */
#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

#define ENC_PPR_BASE           11.0f
#define ENC_GEAR_RATIO         45.0f
#define ENC_QUAD_MULT          4.0f
#define ENC_PULSES_PER_REV     (ENC_PPR_BASE * ENC_GEAR_RATIO * ENC_QUAD_MULT)
#define ENC_PULSES_PER_MM      99.0f /* Measured on the window regulator */
#define ENC_INVERT_DIR         1     /* 1: counter decrements when the glass rises */

#define ENC_STOP_TIMEOUT       20U   /* Update calls without edges before dir = 0 */
#define ENC_CHECK_WINDOW       520U  /* Edge activity per plausibility window */
#define ENC_NET_MIN_DIV        4U    /* |net| must be >= activity / 4 */
#define ENC_SPEED_ALPHA        0.3f  /* EMA weight of the speed filter */

typedef enum {
    ENC_OK = 0,
    ENC_ERR_A,        /* Phase A stuck */
    ENC_ERR_B,        /* Phase B stuck */
    ENC_ERR_PHASE     /* Implausible signal, phase not identified */
} encoder_error_t;

typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t last_hw_cnt;
    volatile int32_t pulse_count; /* Signed, +1 = glass up */
    volatile int8_t direction;    /* 1 up, -1 down, 0 stopped */
    uint32_t stop_timeout_cnt;
    uint32_t last_edge_tick;      /* HAL tick of the last counted edge */

    /* Signal supervision */
    uint32_t activity;            /* Sum of |delta| in the current window */
    int32_t net;                  /* Sum of delta in the current window */
    uint8_t seen_a;               /* Bit0: level 0 seen, bit1: level 1 seen */
    uint8_t seen_b;
    encoder_error_t fault_code;

    /* Kinematics */
    float position_mm;
    float speed_mm_s;
    float angle_deg;              /* Output shaft angle 0..360 */
    int32_t last_speed_count;
    uint32_t last_speed_tick;
} encoder_handle_t;

/** Bind the handle to a timer already configured in encoder mode and start it. */
void Encoder_Init(encoder_handle_t *enc, TIM_HandleTypeDef *htim);

/** Read the hardware counter and supervise the signal; call every 1 ms. */
void Encoder_Update(encoder_handle_t *enc);

/** Recompute position, angle and filtered speed; call every 10 ms. */
void Encoder_CalcKinematics(encoder_handle_t *enc);

/** Overwrite the position reference (end-stop calibration). */
void Encoder_SetPositionMm(encoder_handle_t *enc, float pos_mm);

/** Restart the plausibility window, e.g. on a commanded direction change. */
void Encoder_ResetCheck(encoder_handle_t *enc);

/** Clear a latched signal fault. */
void Encoder_ClearFault(encoder_handle_t *enc);

#endif /* ENCODER_H */
