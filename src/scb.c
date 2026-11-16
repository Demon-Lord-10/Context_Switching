#include "scb.h"

void SCB_TriggerPendSV(void) {
    SCB->ICSR = SCB_ICSR_PENDSVSET_MASK;
}

void SCB_ClearPendSV(void) {
    SCB->ICSR = SCB_ICSR_PENDSVCLR_MASK;
}

void SCB_SetPendSVPriorityLowest(void) {
    SCB->SHPR[2] |= (0xFFUL << 16);          /* SHPR3 bits [23:16] */
}

void SCB_SystemReset(void) {
    __asm volatile ("dsb 0xF": : : "memory");
    SCB->AIRCR = (0x05FAUL << 16) | (1UL << 2);
    __asm volatile ("dsb 0xF": : : "memory");
    while (1);
}
