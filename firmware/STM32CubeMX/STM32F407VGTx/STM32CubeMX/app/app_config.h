/**
 * @file app_config.h
 * @brief Calibration parameters of the power window controller.
 *
 * Thresholds must be validated on the target door with a force gauge
 * (FMVSS 118 / ECE R21: reverse before the clamping force exceeds 100 N).
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Mechanics: position 0 = fully open, WIN_TRAVEL_MM = fully closed */
#define WIN_TRAVEL_MM            400.0f
#define WIN_TOP_SEAL_MM          4.0f    /* Seal zone below the top stop: no pinch check */
#define WIN_BOTTOM_ZONE_MM       4.0f    /* A stall here is the bottom end stop */

/* Motor */
#define MOTOR_DUTY_UP            80U     /* % */
#define MOTOR_DUTY_DOWN          80U     /* % */
#define MOTOR_DUTY_REVERSE       100U    /* % */
#define MOTOR_MAX_RUN_MS         8000U   /* Thermal / runaway protection */

/* Buttons */
#define BTN_AUTO_TAP_MS          400U    /* Release within this time = one-touch */

/* Current sense: BTS7960 IS ratio 8500, R_IS = 1 kOhm */
#define CUR_IS_RATIO             8500.0f
#define CUR_IS_RES_OHM           1000.0f
#define CUR_FILTER_ALPHA         0.2f    /* 1 ms EMA */
#define CUR_ZERO_MAX_MA          800.0f  /* Offset above this = sensor fault */
#define CUR_SAT_RAW              4050U   /* IS saturated = driver fault signal */
#define CUR_SAT_MS               5U
#define CUR_HARD_LIMIT_MA        9000.0f /* Immediate stop */

/* Anti-pinch */
#define PINCH_BLANK_MS           150U    /* Inrush blanking after the ramp */
#define PINCH_CUR_DELTA_MA       1200.0f /* Above learned running current */
#define PINCH_SPEED_RATIO        0.55f   /* Below this fraction of learned speed */
#define PINCH_CONFIRM_TICKS      3U      /* Consecutive 10 ms ticks */
#define PINCH_REF_ALPHA          0.02f   /* Learning rate of the references */
#define STALL_TIME_MS            150U    /* No encoder edge while driven */
#define PINCH_REVERSE_OPEN_MM    200.0f  /* Opening reached after a reversal */
#define PINCH_REVERSE_MIN_MM     50.0f   /* Minimum reversal travel */
#define PINCH_REVERSE_TIME_MS    1000U   /* Reversal time when not calibrated */

/* Encoder supervision */
#define ENC_NO_SIGNAL_MS         300U    /* Driven, current flowing, no edges */
#define ENC_NO_SIGNAL_MIN_MA     300.0f

#endif /* APP_CONFIG_H */
