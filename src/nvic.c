#include "nvic.h"

void NVIC_EnableIRQ(uint32_t irq) {
    NVIC->ISER[irq >> 5] = (1UL << (irq & 0x1F));
}

void NVIC_DisableIRQ(uint32_t irq) {
    NVIC->ICER[irq >> 5] = (1UL << (irq & 0x1F));
}

void NVIC_SetPendingIRQ(uint32_t irq) {
    NVIC->ISPR[irq >> 5] = (1UL << (irq & 0x1F));
}

void NVIC_ClearPendingIRQ(uint32_t irq) {
    NVIC->ICPR[irq >> 5] = (1UL << (irq & 0x1F));
}

void NVIC_SetPriority(uint32_t irq, uint8_t priority) {
    NVIC->IPR[irq] = priority;
}
