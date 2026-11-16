#ifndef NVIC_H
#define NVIC_H

#include <stdint.h>

#define NVIC_BASE                        (0xE000E100UL)

typedef struct {
    volatile uint32_t ISER[16];          /**< 0x000: Interrupt Set-Enable Registers */
    uint32_t RESERVED0[16];
    volatile uint32_t ICER[16];          /**< 0x080: Interrupt Clear-Enable Registers */
    uint32_t RESERVED1[16];
    volatile uint32_t ISPR[16];          /**< 0x100: Interrupt Set-Pending Registers */
    uint32_t RESERVED2[16];
    volatile uint32_t ICPR[16];          /**< 0x180: Interrupt Clear-Pending Registers */
    uint32_t RESERVED3[16];
    volatile uint32_t IABR[16];          /**< 0x200: Interrupt Active Bit Registers */
    uint32_t RESERVED4[48];
    volatile uint8_t  IPR[480];          /**< 0x300: Interrupt Priority Registers */
} NVIC_Type;

#define NVIC                             ((NVIC_Type *)NVIC_BASE)

/* Prototypes */
void NVIC_EnableIRQ(uint32_t irq);
void NVIC_DisableIRQ(uint32_t irq);
void NVIC_SetPendingIRQ(uint32_t irq);
void NVIC_ClearPendingIRQ(uint32_t irq);
void NVIC_SetPriority(uint32_t irq, uint8_t priority);

#endif /* NVIC_H */
