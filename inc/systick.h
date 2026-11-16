#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

#define SYSTICK_BASE                     (0xE000E010UL)

typedef struct {
    volatile uint32_t CSR;               /**< 0x00: Control and Status Register */
    volatile uint32_t RVR;               /**< 0x04: Reload Value Register */
    volatile uint32_t CVR;               /**< 0x08: Current Value Register */
    volatile const uint32_t CALIB;       /**< 0x0C: Calibration Register */
} SysTick_Type;

#define SysTick                          ((SysTick_Type *)SYSTICK_BASE)

#define SYSTICK_CSR_ENABLE_MASK          (1UL << 0)
#define SYSTICK_CSR_TICKINT_MASK         (1UL << 1)
#define SYSTICK_CSR_CLKSOURCE_MASK       (1UL << 2)
#define SYSTICK_CSR_COUNTFLAG_MASK       (1UL << 16)

/* Prototypes */
uint32_t SysTick_Config(uint32_t ticks);
void     SysTick_Enable(void);
void     SysTick_Disable(void);
uint32_t SysTick_GetCountFlag(void);

#endif /* SYSTICK_H */
