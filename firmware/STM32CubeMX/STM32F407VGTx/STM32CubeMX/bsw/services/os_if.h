/**
 * @file os_if.h
 * @brief Services: time-triggered cooperative scheduler on the 1 ms SysTick.
 */
#ifndef OS_IF_H
#define OS_IF_H

#include <stdint.h>

typedef void (*os_task_fn_t)(void);

typedef struct {
    os_task_fn_t fn;
    uint32_t period_ms;
    uint32_t last_ms;
    uint32_t max_exec_us;  /* Worst-case execution time */
} os_task_t;

/** Register the task table (static storage owned by the caller). */
void OsIf_Init(os_task_t *tasks, uint32_t count);

/** Run every due task once; call from the main loop. */
void OsIf_Run(void);

uint32_t OsIf_GetTimeMs(void);
uint32_t OsIf_GetOverrunCount(void);

#endif /* OS_IF_H */
