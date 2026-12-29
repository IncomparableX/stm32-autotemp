#ifndef AUTOTEMP_TIMING_H
#define AUTOTEMP_TIMING_H
#include "main.h"

// Cortex-M3 的 DWT 周期计数器用于微秒时序，SysTick 仍由 HAL 使用。
static inline void Timing_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    __DSB();
    __ISB();
}

static inline void DelayUs(uint32_t us)
{
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    uint32_t start = DWT->CYCCNT;
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) {}
}
#endif
