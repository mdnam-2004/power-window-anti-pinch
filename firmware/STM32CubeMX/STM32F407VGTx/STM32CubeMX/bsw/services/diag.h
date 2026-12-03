/**
 * @file diag.h
 * @brief Services: diagnostic trouble codes (DTC) with occurrence counters.
 */
#ifndef DIAG_H
#define DIAG_H

#include <stdint.h>

typedef enum {
    DTC_ENC_PHASE_A = 0,    /* Encoder phase A stuck */
    DTC_ENC_PHASE_B,        /* Encoder phase B stuck */
    DTC_ENC_IMPLAUSIBLE,    /* Encoder signal implausible */
    DTC_ENC_NO_SIGNAL,      /* Motor runs (current flows) but no edges */
    DTC_CUR_SENSOR,         /* Current sense offset or ADC fault */
    DTC_DRIVER_FAULT,       /* BTS7960 protection (IS saturated) */
    DTC_OVERCURRENT,        /* Hard current limit exceeded */
    DTC_PINCH,              /* Obstacle detected while closing */
    DTC_JAM_OPENING,        /* Glass blocked while opening */
    DTC_RUNTIME_EXCEEDED,   /* Continuous run time limit */
    DTC_NOT_CALIBRATED,     /* Position not normalized, one-touch up locked */
    DTC_COUNT
} dtc_id_t;

void Diag_Init(void);

/** Set a DTC active (rising edge increments its occurrence counter). */
void Diag_Report(dtc_id_t id);

/** Clear an active DTC; occurrence counters are kept. */
void Diag_Clear(dtc_id_t id);

uint8_t Diag_IsActive(dtc_id_t id);
uint32_t Diag_GetActiveMask(void);
uint16_t Diag_GetCount(dtc_id_t id);
const char *Diag_Name(dtc_id_t id);

/** Print DTC transitions over RTT; call every 100 ms. */
void Diag_Task100ms(void);

#endif /* DIAG_H */
