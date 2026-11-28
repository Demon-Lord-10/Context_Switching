#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * Kernel Configuration
 * ============================================================================ */
#define KERNEL_MAX_TASKS        4u          /* Maximum number of user tasks */
#define KERNEL_STACK_SIZE       256u        /* Stack size in words (256 * 4 = 1024 bytes per task) */
#define KERNEL_TICK_HZ          1000u       /* 1000 Hz = 1 ms time slice */

/* ============================================================================
 * Task States & Task Function Pointer
 * ============================================================================ */
typedef enum {
    TASK_STATE_READY = 0,
    TASK_STATE_RUNNING,
    TASK_STATE_BLOCKED,
    TASK_STATE_SUSPENDED,
    TASK_STATE_TERMINATED                   /* Task completed; never scheduled again */
} task_state_t;

typedef void (*task_func_t)(void);

/* ============================================================================
 * Task Control Block (TCB)
 * CRITICAL RULE: 'sp' MUST be the very first member at offset 0x00!
 * In assembly, PendSV_Handler accesses current_task->sp directly via [r0].
 * ============================================================================ */
typedef struct tcb {
    volatile uint32_t *sp;          /**< Offset 0x00: Saved Process Stack Pointer (PSP) */
    uint32_t           id;          /**< Task ID number (0, 1, 2...) */
    task_state_t       state;       /**< Current execution state */
} tcb_t;

/* ============================================================================
 * Kernel Public API
 * ============================================================================ */
void kernel_init(uint32_t cpu_freq_hz);
int  kernel_add_task(task_func_t task, uint32_t *stack_buffer, uint32_t stack_words);
void kernel_start(void);
void kernel_yield(void);
void kernel_task_exit(void);
uint32_t kernel_get_ticks(void);

/* ============================================================================
 * Core Exception Handlers
 * ============================================================================ */
void Systick_Handler(void);
void PendSV_Handler(void);

#endif /* KERNEL_H */
