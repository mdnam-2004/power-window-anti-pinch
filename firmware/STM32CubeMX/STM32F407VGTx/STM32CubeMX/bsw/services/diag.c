/**
 * @file diag.c
 * @brief Services: DTC storage and RTT reporting.
 */
#include "diag.h"
#include "SEGGER_RTT.h"

static uint32_t active_mask = 0U;
static uint32_t reported_mask = 0U;
static uint16_t occurrence[DTC_COUNT];

static const char *const dtc_names[DTC_COUNT] = {
    "ENC_PHASE_A", "ENC_PHASE_B", "ENC_IMPLAUSIBLE", "ENC_NO_SIGNAL",
    "CUR_SENSOR", "DRIVER_FAULT", "OVERCURRENT", "PINCH",
    "JAM_OPENING", "RUNTIME_EXCEEDED", "NOT_CALIBRATED",
};

void Diag_Init(void)
{
    active_mask = 0U;
    reported_mask = 0U;
    for (uint32_t i = 0U; i < DTC_COUNT; i++) {
        occurrence[i] = 0U;
    }
}

void Diag_Report(dtc_id_t id)
{
    if (id >= DTC_COUNT) {
        return;
    }
    uint32_t bit = 1UL << id;
    if ((active_mask & bit) == 0U) {
        active_mask |= bit;
        if (occurrence[id] < 0xFFFFU) {
            occurrence[id]++;
        }
    }
}

void Diag_Clear(dtc_id_t id)
{
    if (id < DTC_COUNT) {
        active_mask &= ~(1UL << id);
    }
}

uint8_t Diag_IsActive(dtc_id_t id)
{
    return (id < DTC_COUNT) ? (uint8_t)((active_mask >> id) & 1U) : 0U;
}

uint32_t Diag_GetActiveMask(void)
{
    return active_mask;
}

uint16_t Diag_GetCount(dtc_id_t id)
{
    return (id < DTC_COUNT) ? occurrence[id] : 0U;
}

const char *Diag_Name(dtc_id_t id)
{
    return (id < DTC_COUNT) ? dtc_names[id] : "?";
}

void Diag_Task100ms(void)
{
    uint32_t changed = active_mask ^ reported_mask;
    if (changed == 0U) {
        return;
    }
    for (uint32_t i = 0U; i < DTC_COUNT; i++) {
        uint32_t bit = 1UL << i;
        if (changed & bit) {
            SEGGER_RTT_printf(0, "DTC %s %s (count %u)\n", dtc_names[i],
                              (active_mask & bit) ? "SET" : "CLEARED", (unsigned)occurrence[i]);
        }
    }
    reported_mask = active_mask;
}
