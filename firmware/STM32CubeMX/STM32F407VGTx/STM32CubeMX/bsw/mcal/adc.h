/**
 * @file adc.h
 * @brief MCAL: register-level single-channel ADC1 driver.
 *
 * ADC1 IN10 on PC0 samples the BTS7960 IS (current sense) output.
 * The HAL ADC module is not used to keep the CubeMX configuration unchanged.
 */
#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#define ADC_FULL_SCALE 4095U
#define ADC_VREF_MV    3300U

/** Configure PC0 as analog input and ADC1 for software-triggered conversions. */
void Adc_Init(void);

/**
 * Blocking single conversion (about 25 us).
 * @param[out] value 12-bit result
 * @return 0 on success, -1 on timeout
 */
int Adc_Read(uint16_t *value);

#endif /* ADC_H */
