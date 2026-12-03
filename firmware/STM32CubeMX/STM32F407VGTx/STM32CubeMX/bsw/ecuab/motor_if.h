/**
 * @file motor_if.h
 * @brief ECU abstraction: window motor (direction, ramp, run time).
 */
#ifndef MOTOR_IF_H
#define MOTOR_IF_H

#include <stdint.h>

typedef enum {
    MOTOR_IF_STOP = 0,
    MOTOR_IF_UP,
    MOTOR_IF_DOWN
} motor_if_dir_t;

void MotorIf_Init(void);

/** Start or continue moving with a soft start. */
void MotorIf_Run(motor_if_dir_t dir, uint8_t duty_pct);

/** Ramped stop. */
void MotorIf_Stop(void);

/** Immediate stop (dynamic brake), used for pinch and faults. */
void MotorIf_Brake(void);

/** Ramp handling and run-time accounting; call every 10 ms. */
void MotorIf_Task10ms(void);

motor_if_dir_t MotorIf_GetDir(void);   /* Commanded direction */
uint8_t MotorIf_IsDriven(void);        /* Output duty > 0 */
uint8_t MotorIf_IsRampDone(void);      /* Output duty reached the target */
uint32_t MotorIf_GetRunTimeMs(void);   /* Time since the current run started */
uint32_t MotorIf_GetStoppedTimeMs(void);

#endif /* MOTOR_IF_H */
