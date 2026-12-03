/**
 * @file window_ctrl.c
 * @brief Application: power window state machine with anti-pinch protection.
 */
#include "window_ctrl.h"
#include "app_config.h"
#include "button.h"
#include "dio.h"
#include "motor_if.h"
#include "hall_if.h"
#include "current_if.h"
#include "diag.h"
#include "stm32f4xx_hal.h"
#include "SEGGER_RTT.h"

#define NORMALIZE_HOLD_MS   1000U
#define ZERO_CAL_DELAY_MS   300U
#define LED_BLINK_MS        250U
#define POS_OVERRUN_MM      20.0f

enum { REF_UP = 0, REF_DOWN = 1 };

typedef struct {
    wc_state_t state;
    uint32_t state_tick;
    uint32_t press_tick;
    uint32_t ramp_done_tick;
    uint8_t ramp_done;
    uint8_t calibrated;
    uint8_t enc_failed;
    uint8_t zero_cal_done;
    uint8_t pinch_cnt;
    uint8_t ref_valid[2];
    float cur_ref[2];
    float spd_ref[2];
    float reverse_target_mm;
    uint32_t led_tick;
} wc_ctx_t;

static wc_ctx_t wc;

static const char *const state_names[WC_STATE_COUNT] = {
    "IDLE", "MAN_UP", "MAN_DOWN", "AUTO_UP", "AUTO_DOWN", "REVERSE", "NORMALIZE", "BLOCKED",
};

static void set_state(wc_state_t s)
{
    wc.state = s;
    wc.state_tick = HAL_GetTick();
}

static uint32_t state_ms(void)
{
    return HAL_GetTick() - wc.state_tick;
}

static uint8_t cur_ok(void)
{
    return (uint8_t)(CurrentIf_GetFault() == CUR_OK);
}

static uint8_t enc_ok(void)
{
    return (uint8_t)(!wc.enc_failed);
}

static void set_calibrated(uint8_t on)
{
    wc.calibrated = on;
    if (on) {
        Diag_Clear(DTC_NOT_CALIBRATED);
    } else {
        Diag_Report(DTC_NOT_CALIBRATED);
    }
}

static void clear_event_dtcs(void)
{
    Diag_Clear(DTC_PINCH);
    Diag_Clear(DTC_JAM_OPENING);
    Diag_Clear(DTC_RUNTIME_EXCEEDED);
    Diag_Clear(DTC_OVERCURRENT);
}

static void start_move(wc_state_t s, motor_if_dir_t dir, uint8_t duty)
{
    clear_event_dtcs();
    wc.ramp_done = 0U;
    wc.pinch_cnt = 0U;
    HallIf_RestartCheck();
    MotorIf_Run(dir, duty);
    set_state(s);
}

static void stop_and_block(uint8_t brake)
{
    if (brake) {
        MotorIf_Brake();
    } else {
        MotorIf_Stop();
    }
    wc.zero_cal_done = 0U;
    set_state(WC_BLOCKED);
}

static void start_reverse(void)
{
    float pos = HallIf_GetPositionMm();

    MotorIf_Brake();
    Diag_Report(DTC_PINCH);

    if (wc.calibrated) {
        float target = WIN_TRAVEL_MM - PINCH_REVERSE_OPEN_MM;
        if (pos - PINCH_REVERSE_MIN_MM < target) {
            target = pos - PINCH_REVERSE_MIN_MM;
        }
        wc.reverse_target_mm = (target < 0.0f) ? 0.0f : target;
    }
    start_move(WC_PINCH_REVERSE, MOTOR_IF_DOWN, MOTOR_DUTY_REVERSE);
}

/* Latch sensor faults into DTCs; an encoder fault invalidates the position */
static void monitor_sensors(void)
{
    switch (HallIf_GetFault()) {
    case ENC_ERR_A:     Diag_Report(DTC_ENC_PHASE_A); wc.enc_failed = 1U; break;
    case ENC_ERR_B:     Diag_Report(DTC_ENC_PHASE_B); wc.enc_failed = 1U; break;
    case ENC_ERR_PHASE: Diag_Report(DTC_ENC_IMPLAUSIBLE); wc.enc_failed = 1U; break;
    case ENC_OK:
    default:            break;
    }

    switch (CurrentIf_GetFault()) {
    case CUR_ERR_ADC:
    case CUR_ERR_OFFSET: Diag_Report(DTC_CUR_SENSOR); break;
    case CUR_ERR_DRIVER: Diag_Report(DTC_DRIVER_FAULT); break;
    case CUR_OK:
    default:             Diag_Clear(DTC_CUR_SENSOR); break;
    }

    if (wc.enc_failed && wc.calibrated) {
        set_calibrated(0U);
    }

    /* Position far beyond the travel means the reference is lost */
    if (wc.calibrated) {
        float pos = HallIf_GetPositionMm();
        if (pos > WIN_TRAVEL_MM + POS_OVERRUN_MM || pos < -POS_OVERRUN_MM) {
            set_calibrated(0U);
        }
    }
}

/* Checks valid in every moving state; returns 1 if the move was aborted */
static uint8_t check_hard_limits(motor_if_dir_t dir)
{
    if (CurrentIf_GetFault() == CUR_ERR_DRIVER) {
        stop_and_block(1U);
        return 1U;
    }
    if (cur_ok() && CurrentIf_GetRawMa() > CUR_HARD_LIMIT_MA) {
        Diag_Report(DTC_OVERCURRENT);
        if (dir == MOTOR_IF_UP && wc.state != WC_PINCH_REVERSE) {
            start_reverse();
        } else {
            stop_and_block(1U);
        }
        return 1U;
    }
    if (MotorIf_GetRunTimeMs() > MOTOR_MAX_RUN_MS) {
        Diag_Report(DTC_RUNTIME_EXCEEDED);
        stop_and_block(1U);
        return 1U;
    }
    return 0U;
}

/* Blanking: no detection while ramping and PINCH_BLANK_MS after it */
static uint8_t in_blanking(void)
{
    uint32_t now = HAL_GetTick();
    if (!wc.ramp_done) {
        if (!MotorIf_IsRampDone()) {
            return 1U;
        }
        wc.ramp_done = 1U;
        wc.ramp_done_tick = now;
    }
    return (uint8_t)(now - wc.ramp_done_tick < PINCH_BLANK_MS);
}

typedef enum {
    MOTION_OK = 0,
    MOTION_STALL,       /* No movement while driven with elevated current */
    MOTION_OBSTACLE,    /* Confirmed current rise or speed drop */
} motion_eval_t;

/* Evaluate the motion against the learned references */
static motion_eval_t eval_motion(uint8_t ref)
{
    float cur = CurrentIf_GetMa();
    float spd = HallIf_GetSpeedMmS();
    float spd_abs = (spd < 0.0f) ? -spd : spd;

    if (in_blanking()) {
        return MOTION_OK;
    }

    if (!wc.ref_valid[ref]) {
        wc.cur_ref[ref] = cur;
        wc.spd_ref[ref] = spd_abs;
        wc.ref_valid[ref] = 1U;
    }

    /* Stall, or encoder without signal: tell them apart by the current */
    if (enc_ok() && HallIf_GetMsSinceEdge() > STALL_TIME_MS) {
        uint8_t cur_normal = (uint8_t)(cur_ok() && cur > ENC_NO_SIGNAL_MIN_MA &&
                                       cur < wc.cur_ref[ref] + 0.5f * PINCH_CUR_DELTA_MA);
        if (!cur_normal) {
            return MOTION_STALL;
        }
        if (HallIf_GetMsSinceEdge() > ENC_NO_SIGNAL_MS) {
            Diag_Report(DTC_ENC_NO_SIGNAL);
            wc.enc_failed = 1U;
            set_calibrated(0U);
        }
        return MOTION_OK;
    }

    uint8_t cur_hit = (uint8_t)(cur_ok() && cur > wc.cur_ref[ref] + PINCH_CUR_DELTA_MA);
    uint8_t spd_hit = (uint8_t)(enc_ok() && spd_abs < wc.spd_ref[ref] * PINCH_SPEED_RATIO);

    if (cur_hit || spd_hit) {
        if (++wc.pinch_cnt >= PINCH_CONFIRM_TICKS) {
            return MOTION_OBSTACLE;
        }
    } else {
        wc.pinch_cnt = 0U;
        wc.cur_ref[ref] += PINCH_REF_ALPHA * (cur - wc.cur_ref[ref]);
        wc.spd_ref[ref] += PINCH_REF_ALPHA * (spd_abs - wc.spd_ref[ref]);
    }
    return MOTION_OK;
}

static void handle_up_motion(void)
{
    if (check_hard_limits(MOTOR_IF_UP)) {
        return;
    }

    motion_eval_t m = eval_motion(REF_UP);
    if (m == MOTION_OK) {
        return;
    }

    if (!wc.calibrated) {
        /* Hold-to-run only: stop at the obstacle or end stop, never auto-reverse.
         * A stall while UP is still held may be the top stop: offer normalization. */
        MotorIf_Brake();
        wc.zero_cal_done = 0U;
        set_state((m == MOTION_STALL && wc.state == WC_MANUAL_UP && enc_ok()) ? WC_NORMALIZE
                                                                              : WC_BLOCKED);
        return;
    }

    float pos = HallIf_GetPositionMm();
    if (m == MOTION_STALL && pos >= WIN_TRAVEL_MM - WIN_TOP_SEAL_MM) {
        /* Top stop reached inside the seal zone: re-reference */
        HallIf_SetPositionMm(WIN_TRAVEL_MM);
        stop_and_block(1U);
        return;
    }
    if (pos >= WIN_TRAVEL_MM - WIN_TOP_SEAL_MM) {
        return; /* Seal friction is expected near the top */
    }
    start_reverse();
}

static void handle_down_motion(void)
{
    if (check_hard_limits(MOTOR_IF_DOWN)) {
        return;
    }

    uint8_t reversing = (uint8_t)(wc.state == WC_PINCH_REVERSE);
    motion_eval_t m = eval_motion(REF_DOWN);

    if (reversing) {
        uint8_t done = wc.calibrated ? (uint8_t)(HallIf_GetPositionMm() <= wc.reverse_target_mm)
                                     : (uint8_t)(state_ms() >= PINCH_REVERSE_TIME_MS);
        if (done) {
            stop_and_block(0U);
            return;
        }
    }
    if (m == MOTION_OK) {
        return;
    }

    if (!enc_ok() || !wc.calibrated || HallIf_GetPositionMm() <= WIN_BOTTOM_ZONE_MM) {
        if (enc_ok() && m == MOTION_STALL) {
            /* Bottom stop: valid position reference */
            HallIf_SetPositionMm(0.0f);
            set_calibrated(1U);
        }
    } else {
        Diag_Report(DTC_JAM_OPENING);
    }
    stop_and_block(1U);
}

static uint8_t auto_up_allowed(void)
{
    return (uint8_t)(wc.calibrated && enc_ok());
}

static void update_leds(void)
{
    motor_if_dir_t dir = MotorIf_GetDir();
    uint32_t faults = Diag_GetActiveMask() & ~(1UL << DTC_NOT_CALIBRATED);

    if (dir == MOTOR_IF_UP) {
        Dio_Write(LED_1, DIO_HIGH);
        Dio_Write(LED_0, DIO_LOW);
    } else if (dir == MOTOR_IF_DOWN) {
        Dio_Write(LED_1, DIO_LOW);
        Dio_Write(LED_0, DIO_HIGH);
    } else if (faults != 0U) {
        if (HAL_GetTick() - wc.led_tick >= LED_BLINK_MS) {
            wc.led_tick = HAL_GetTick();
            Dio_Toggle(LED_0);
            Dio_Write(LED_1, DIO_LOW);
        }
    } else {
        Dio_Write(LED_1, DIO_LOW);
        Dio_Write(LED_0, DIO_LOW);
    }
}

void WindowCtrl_Init(void)
{
    wc = (wc_ctx_t){0};
    set_calibrated(0U);
    set_state(WC_IDLE);
}

void WindowCtrl_Task10ms(void)
{
    uint8_t up_held = Button_IsHeld(BTN_UP);
    uint8_t down_held = Button_IsHeld(BTN_DOWN);
    uint8_t up_edge = Button_GetFlag(BTN_UP);
    uint8_t down_edge = Button_GetFlag(BTN_DOWN);

    monitor_sensors();

    switch (wc.state) {
    case WC_IDLE:
        HallIf_RestartCheck();
        if (!wc.zero_cal_done && MotorIf_GetStoppedTimeMs() >= ZERO_CAL_DELAY_MS) {
            if (CurrentIf_GetFault() == CUR_ERR_OFFSET) {
                CurrentIf_ClearFault();
            }
            CurrentIf_CalibrateZero();
            wc.zero_cal_done = 1U;
        }
        if (up_held && down_held) {
            break;
        }
        if (up_edge) {
            wc.press_tick = HAL_GetTick();
            start_move(WC_MANUAL_UP, MOTOR_IF_UP, MOTOR_DUTY_UP);
        } else if (down_edge) {
            wc.press_tick = HAL_GetTick();
            start_move(WC_MANUAL_DOWN, MOTOR_IF_DOWN, MOTOR_DUTY_DOWN);
        }
        break;

    case WC_MANUAL_UP:
        if (down_held) {
            stop_and_block(0U);
        } else if (!up_held) {
            if (HAL_GetTick() - wc.press_tick < BTN_AUTO_TAP_MS && auto_up_allowed()) {
                wc.state = WC_AUTO_UP; /* Keep the state tick of the move */
            } else {
                MotorIf_Stop();
                wc.zero_cal_done = 0U;
                set_state(WC_IDLE);
            }
        } else {
            handle_up_motion();
        }
        break;

    case WC_AUTO_UP:
        if (up_edge || down_edge) {
            stop_and_block(0U);
        } else {
            handle_up_motion();
        }
        break;

    case WC_MANUAL_DOWN:
        if (up_held) {
            stop_and_block(0U);
        } else if (!down_held) {
            if (HAL_GetTick() - wc.press_tick < BTN_AUTO_TAP_MS) {
                wc.state = WC_AUTO_DOWN;
            } else {
                MotorIf_Stop();
                wc.zero_cal_done = 0U;
                set_state(WC_IDLE);
            }
        } else {
            handle_down_motion();
        }
        break;

    case WC_AUTO_DOWN:
        if (up_edge || down_edge) {
            stop_and_block(0U);
        } else {
            handle_down_motion();
        }
        break;

    case WC_PINCH_REVERSE:
        /* Buttons are ignored until the reversal is complete */
        handle_down_motion();
        break;

    case WC_NORMALIZE:
        HallIf_RestartCheck();
        if (!up_held) {
            set_state(WC_IDLE);
        } else if (state_ms() >= NORMALIZE_HOLD_MS) {
            HallIf_SetPositionMm(WIN_TRAVEL_MM);
            set_calibrated(1U);
            set_state(WC_BLOCKED);
        }
        break;

    case WC_BLOCKED:
    default:
        HallIf_RestartCheck();
        if (!up_held && !down_held) {
            (void)Button_GetFlag(BTN_UP);
            (void)Button_GetFlag(BTN_DOWN);
            set_state(WC_IDLE);
        }
        break;
    }

    update_leds();
}

void WindowCtrl_Telemetry(void)
{
    int32_t pos_01 = (int32_t)(HallIf_GetPositionMm() * 10.0f);
    int32_t pos_abs = (pos_01 < 0) ? -pos_01 : pos_01;

    SEGGER_RTT_printf(0, "%s pos=%s%d.%d mm spd=%d mm/s cur=%d mA ref=%d cal=%u dtc=0x%03X\n",
                      state_names[wc.state], (pos_01 < 0) ? "-" : "",
                      (int)(pos_abs / 10), (int)(pos_abs % 10),
                      (int)HallIf_GetSpeedMmS(), (int)CurrentIf_GetMa(),
                      (int)wc.cur_ref[REF_UP], (unsigned)wc.calibrated,
                      (unsigned)Diag_GetActiveMask());
}

wc_state_t WindowCtrl_GetState(void)
{
    return wc.state;
}

const char *WindowCtrl_StateName(wc_state_t s)
{
    return (s < WC_STATE_COUNT) ? state_names[s] : "?";
}

uint8_t WindowCtrl_IsCalibrated(void)
{
    return wc.calibrated;
}
