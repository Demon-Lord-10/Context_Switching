#ifndef SCB_H
#define SCB_H

#include <stdint.h>

#define SCB_BASE                         (0xE000ED00UL)

typedef struct {
    volatile const uint32_t CPUID;       /**< 0x000: CPUID Base Register */
    volatile uint32_t       ICSR;        /**< 0x004: Interrupt Control and State Register */
    volatile uint32_t       VTOR;        /**< 0x008: Vector Table Offset Register */
    volatile uint32_t       AIRCR;       /**< 0x00C: Application Interrupt and Reset Control Register */
    volatile uint32_t       SCR;         /**< 0x010: System Control Register */
    volatile uint32_t       CCR;         /**< 0x014: Configuration and Control Register */
    volatile uint32_t       SHPR[3];     /**< 0x018 - 0x020: System Handler Priority Registers */
    volatile uint32_t       SHCSR;       /**< 0x024: System Handler Control and State Register */
    volatile uint32_t       CFSR;        /**< 0x028: Configurable Fault Status Register */
    volatile uint32_t       HFSR;        /**< 0x02C: HardFault Status Register */
    volatile uint32_t       DFSR;        /**< 0x030: Debug Fault Status Register */
    volatile uint32_t       MMFAR;       /**< 0x034: MemManage Fault Address Register */
    volatile uint32_t       BFAR;        /**< 0x038: BusFault Address Register */
    volatile uint32_t       AFSR;        /**< 0x03C: Auxiliary Fault Status Register */
} SCB_Type;

#define SCB                              ((SCB_Type *)SCB_BASE)

#define SCB_ICSR_VECTACTIVE_MASK         (0x1FFUL)
#define SCB_ICSR_RETTOBASE_MASK          (0x800UL)
#define SCB_ICSR_PENDSTSET_MASK          (1UL << 26)
#define SCB_ICSR_PENDSTCLR_MASK          (1UL << 25)
#define SCB_ICSR_PENDSVCLR_MASK          (1UL << 27)
#define SCB_ICSR_PENDSVSET_MASK          (1UL << 28)
#define SCB_ICSR_NMIPENDSET_MASK         (1UL << 31)

/* Prototypes */
void SCB_TriggerPendSV(void);
void SCB_ClearPendSV(void);
void SCB_SetPendSVPriorityLowest(void);
void SCB_SystemReset(void);

#endif /* SCB_H */
