/**
 * @file current_if.h
 * @brief ECU abstraction: motor current from the BTS7960 IS output.
 *
 * Samples at 1 kHz, filters with an EMA, learns the zero offset while the
 * motor is off and flags an implausible offset or a saturated IS signal
 * (the BTS7960 drives IS high on over-temperature or over-current).
 */
#ifndef CURRENT_IF_H
#define CURRENT_IF_H

#include <stdint.h>

typedef enum {
    CUR_OK = 0,
    CUR_ERR_ADC,      /* Conversion timeout */
    CUR_ERR_OFFSET,   /* Zero offset out of range: sensor or wiring fault */
    CUR_ERR_DRIVER    /* IS saturated: driver protection active */
} current_fault_t;

void CurrentIf_Init(void);

/** Sample and filter; call every 1 ms. */
void CurrentIf_Task1ms(void);

/** Learn the zero offset; call only while the motor is off and settled. */
void CurrentIf_CalibrateZero(void);

float CurrentIf_GetMa(void);       /* Filtered, offset-corrected */
float CurrentIf_GetRawMa(void);    /* Last unfiltered sample */
current_fault_t CurrentIf_GetFault(void);
void CurrentIf_ClearFault(void);

#endif /* CURRENT_IF_H */
