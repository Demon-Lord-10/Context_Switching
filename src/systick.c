#include "systick.h"

uint32_t SysTick_Config(uint32_t ticks) {
    if ((ticks - 1UL) > 0x00FFFFFFUL) {
        return 1;
    }

    SysTick->RVR = ticks - 1UL;
    SysTick->CVR = 0UL;
    SysTick->CSR = SYSTICK_CSR_CLKSOURCE_MASK |
        SYSTICK_CSR_TICKINT_MASK   |
        SYSTICK_CSR_ENABLE_MASK;
    return 0;
}

void SysTick_Enable(void) {
    SysTick->CSR = SYSTICK_CSR_CLKSOURCE_MASK |
        SYSTICK_CSR_TICKINT_MASK   |
        SYSTICK_CSR_ENABLE_MASK;
}

void SysTick_Disable(void) {
    SysTick->CSR = 0UL;
}

uint32_t SysTick_GetCountFlag(void) {
    return (SysTick->CSR & SYSTICK_CSR_COUNTFLAG_MASK) ? 1U : 0U;
}
