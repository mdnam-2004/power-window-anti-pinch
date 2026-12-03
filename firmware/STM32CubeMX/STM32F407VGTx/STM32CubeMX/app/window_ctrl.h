/**
 * @file window_ctrl.h
 * @brief Application: power window state machine with anti-pinch protection.
 *
 * Operation
 *  - Short press (< BTN_AUTO_TAP_MS): one-touch (auto) up/down.
 *  - Long press: manual, the glass moves while the button is held.
 *  - Any press during an auto move, or both buttons, stops the glass.
 *
 * Protection
 *  - Pinch while closing: current rise over the learned running current,
 *    speed drop under the learned speed, or stall. The motor is braked and
 *    reversed to at least PINCH_REVERSE_OPEN_MM opening.
 *  - Jam while opening: braked, no reversal (reversing would close the window).
 *  - Hard over-current, driver fault and maximum run time.
 *  - Sensor faults degrade the function: no encoder means hold-to-run up only.
 *
 * Normalization: until both a position reference and a working encoder exist,
 * one-touch up is locked. Holding UP against the top stop for
 * NORMALIZE_HOLD_MS (or opening fully) learns the reference.
 */
#ifndef WINDOW_CTRL_H
#define WINDOW_CTRL_H

#include <stdint.h>

typedef enum {
    WC_IDLE = 0,
    WC_MANUAL_UP,
    WC_MANUAL_DOWN,
    WC_AUTO_UP,
    WC_AUTO_DOWN,
    WC_PINCH_REVERSE,
    WC_NORMALIZE,     /* Stopped at the top while not normalized, UP still held */
    WC_BLOCKED,       /* Stopped, waiting for all buttons to be released */
    WC_STATE_COUNT
} wc_state_t;

void WindowCtrl_Init(void);
void WindowCtrl_Task10ms(void);

/** Print a telemetry line over RTT; call every 100 ms. */
void WindowCtrl_Telemetry(void);

wc_state_t WindowCtrl_GetState(void);
const char *WindowCtrl_StateName(wc_state_t s);
uint8_t WindowCtrl_IsCalibrated(void);

#endif /* WINDOW_CTRL_H */
