/**
 * @file os_if.c
 * @brief Services: cooperative scheduler with execution-time monitoring.
 */
#include "os_if.h"
#include "stm32f4xx_hal.h"
#include <stddef.h>

static os_task_t *task_tab = NULL;
static uint32_t task_cnt = 0U;
static uint32_t overruns = 0U;

/* DWT cycle counter for execution-time measurement */
static void cycle_counter_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void OsIf_Init(os_task_t *tasks, uint32_t count)
{
    task_tab = tasks;
    task_cnt = count;
    cycle_counter_init();

    uint32_t now = HAL_GetTick();
    for (uint32_t i = 0U; i < task_cnt; i++) {
        task_tab[i].last_ms = now;
        task_tab[i].max_exec_us = 0U;
    }
}

void OsIf_Run(void)
{
    uint32_t cycles_per_us = SystemCoreClock / 1000000U;

    for (uint32_t i = 0U; i < task_cnt; i++) {
        os_task_t *t = &task_tab[i];
        uint32_t now = HAL_GetTick();
        uint32_t elapsed = now - t->last_ms;

        if (elapsed < t->period_ms) {
            continue;
        }
        if (elapsed >= 2U * t->period_ms) {
            overruns++; /* At least one activation was missed */
            t->last_ms = now;
        } else {
            t->last_ms += t->period_ms; /* Keep a drift-free grid */
        }

        uint32_t start = DWT->CYCCNT;
        t->fn();
        uint32_t us = (DWT->CYCCNT - start) / cycles_per_us;
        if (us > t->max_exec_us) {
            t->max_exec_us = us;
        }
    }
}

uint32_t OsIf_GetTimeMs(void)
{
    return HAL_GetTick();
}

uint32_t OsIf_GetOverrunCount(void)
{
    return overruns;
}
