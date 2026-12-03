/**
 * @file current_if.c
 * @brief ECU abstraction: motor current measurement and supervision.
 */
#include "current_if.h"
#include "adc.h"
#include "app_config.h"

#define ZERO_SAMPLES 32U

static float filt_ma = 0.0f;
static float raw_ma = 0.0f;
static float zero_ma = 0.0f;
static uint32_t sat_ms = 0U;
static current_fault_t fault = CUR_OK;

/* IS current = I_load / ratio, V_IS = I_IS * R_IS */
static float raw_to_ma(uint16_t raw)
{
    float mv = (float)raw * (float)ADC_VREF_MV / (float)ADC_FULL_SCALE;
    return mv / CUR_IS_RES_OHM * CUR_IS_RATIO;
}

void CurrentIf_Init(void)
{
    Adc_Init();
    CurrentIf_CalibrateZero();
}

void CurrentIf_CalibrateZero(void)
{
    uint32_t sum = 0U;
    uint16_t v = 0U;

    for (uint32_t i = 0U; i < ZERO_SAMPLES; i++) {
        if (Adc_Read(&v) != 0) {
            fault = CUR_ERR_ADC;
            return;
        }
        sum += v;
    }
    float offset = raw_to_ma((uint16_t)(sum / ZERO_SAMPLES));
    if (offset > CUR_ZERO_MAX_MA) {
        fault = CUR_ERR_OFFSET;
        return;
    }
    zero_ma = offset;
}

void CurrentIf_Task1ms(void)
{
    uint16_t v = 0U;

    if (Adc_Read(&v) != 0) {
        fault = CUR_ERR_ADC;
        return;
    }

    if (v >= CUR_SAT_RAW) {
        if (++sat_ms >= CUR_SAT_MS) {
            fault = CUR_ERR_DRIVER;
        }
    } else {
        sat_ms = 0U;
    }

    raw_ma = raw_to_ma(v) - zero_ma;
    if (raw_ma < 0.0f) {
        raw_ma = 0.0f;
    }
    filt_ma += CUR_FILTER_ALPHA * (raw_ma - filt_ma);
}

float CurrentIf_GetMa(void)
{
    return filt_ma;
}

float CurrentIf_GetRawMa(void)
{
    return raw_ma;
}

current_fault_t CurrentIf_GetFault(void)
{
    return fault;
}

void CurrentIf_ClearFault(void)
{
    fault = CUR_OK;
    sat_ms = 0U;
}
