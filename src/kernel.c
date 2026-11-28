#include "kernel.h"
#include "scb.h"
#include "systick.h"

#define KERNEL_IDLE_STACK_SIZE  64u

/* Global task table and pointers accessed by C and inline assembly */
tcb_t  task_table[KERNEL_MAX_TASKS];
tcb_t *current_task = 0;
tcb_t *next_task    = 0;

/* Internal Idle Task (runs when no user tasks are ready) */
static tcb_t    idle_tcb;
static uint32_t idle_stack[KERNEL_IDLE_STACK_SIZE] __attribute__((aligned(8)));

static uint32_t task_count       = 0;
static uint32_t current_task_idx = 0;
static uint32_t system_ticks     = 0;
static uint32_t kernel_cpu_freq  = 48000000u;

/* ============================================================================
 * PendSV Handler (Pure Inline Assembly Context Switcher)
 * ============================================================================ */
void __attribute__((naked)) PendSV_Handler(void) {
    __asm volatile (
            "cpsid i                    \n" /* 1. Disable interrupts during swap */
            "mrs   r0, psp              \n" /* 2. Get current task PSP */
            "stmdb r0!, {r4-r11}        \n" /* 3. Save software frame (r4-r11) to task stack */
            "ldr   r1, =current_task    \n" /* 4. Save updated SP into current_task->sp */
            "ldr   r2, [r1]             \n"
            "str   r0, [r2]             \n"
            "ldr   r3, =next_task       \n" /* 5. current_task = next_task */
            "ldr   r4, [r3]             \n"
            "str   r4, [r1]             \n"
            "ldr   r0, [r4]             \n" /* 6. Load new task's SP */
            "ldmia r0!, {r4-r11}        \n" /* 7. Restore new task's r4-r11 */
            "msr   psp, r0              \n" /* 8. Update CPU PSP to new task's stack */
            "cpsie i                    \n" /* 9. Re-enable interrupts */
            "ldr   lr, =0xFFFFFFFD      \n" /* 10. EXC_RETURN: Thread Mode, use PSP */
            "bx    lr                   \n" /* Hardware auto-pops r0-r3, r12, LR, PC, xPSR */
            );
}

/* ============================================================================
 * Kernel Launcher (Launches initial task in pure inline assembly)
 * ============================================================================ */
static void __attribute__((naked)) kernel_launch(void) {
    __asm volatile (
            "ldr   r1, =current_task    \n" /* r1 = &current_task */
            "ldr   r2, [r1]             \n" /* r2 = current_task TCB */
            "ldr   r0, [r2]             \n" /* r0 = current_task->sp */
            "ldmia r0!, {r4-r11}        \n" /* Pop software registers (r4-r11) */
            "msr   psp, r0              \n" /* Point PSP to hardware frame */
            "mov   r3, #2               \n" /* CONTROL bit 1 = 1: use PSP in Thread Mode */
            "msr   control, r3          \n"
            "isb                        \n"
            "cpsie i                    \n" /* Enable interrupts */
            "pop   {r0-r3, r12, lr}     \n" /* Pop hardware frame */
            "pop   {pc}                 \n" /* Jump directly into Task! */
            );
}

/* ============================================================================
 * Task Stack Initializer (Prepares fake exception stack frame)
 * ============================================================================ */
static uint32_t *task_stack_init(task_func_t task, uint32_t *stack_buffer, uint32_t stack_words) {
    uint32_t *sp = &stack_buffer[stack_words];
    sp = (uint32_t *)((uint32_t)sp & ~0x7UL); /* 8-byte aligned (AAPCS) */

    /* Fake Hardware Frame (Popped automatically by CPU upon return) */
    *(--sp) = (1UL << 24);                /* xPSR: Thumb bit (T) MUST be 1 */
    *(--sp) = (uint32_t)task;             /* PC: Task entry function */
    *(--sp) = (uint32_t)kernel_task_exit; /* LR: Return address if task returns */
    *(--sp) = 0x12121212UL;               /* r12 */
    *(--sp) = 0x03030303UL;               /* r3 */
    *(--sp) = 0x02020202UL;               /* r2 */
    *(--sp) = 0x01010101UL;               /* r1 */
    *(--sp) = 0x00000000UL;               /* r0 */

    /* Fake Software Frame (Popped by PendSV) */
    *(--sp) = 0x11111111UL;               /* r11 */
    *(--sp) = 0x10101010UL;               /* r10 */
    *(--sp) = 0x09090909UL;               /* r9 */
    *(--sp) = 0x08080808UL;               /* r8 */
    *(--sp) = 0x07070707UL;               /* r7 */
    *(--sp) = 0x06060606UL;               /* r6 */
    *(--sp) = 0x05050505UL;               /* r5 */
    *(--sp) = 0x04040404UL;               /* r4 */

    return sp;
}

/* ============================================================================
 * Idle Task (Runs when all user tasks are terminated or waiting)
 * ============================================================================ */
static void kernel_idle_task(void) {
    while (1) {
        __asm volatile ("wfi"); /* Wait For Interrupt: Low-power CPU sleep */
    }
}

/* ============================================================================
 * Task Termination: Called automatically when any task exits/returns
 * ============================================================================ */
void kernel_task_exit(void) {
    /* 1. Mark task terminated so it is never scheduled again */
    if (current_task != 0 && current_task != &idle_tcb) {
        current_task->state = TASK_STATE_TERMINATED;
    }

    /* 2. Yield immediately to next ready task */
    kernel_yield();

    /* Safety fallback: if all tasks dead, sleep here */
    while (1) {
        __asm volatile ("wfi");
    }
}

/* ============================================================================
 * Round-Robin Scheduler (Finds next READY task, falls back to Idle Task)
 * ============================================================================ */
static void schedule_next(void) {
    /* Search for the next READY user task */
    for (uint32_t i = 0; i < task_count; i++) {
        current_task_idx++;
        if (current_task_idx >= task_count) {
            current_task_idx = 0;
        }

        if (task_table[current_task_idx].state == TASK_STATE_READY) {
            next_task = &task_table[current_task_idx];
            return;
        }
    }

    /* No user tasks are READY -> Run the Idle Task */
    next_task = &idle_tcb;
}

/* ============================================================================
 * Kernel Public API
 * ============================================================================ */

void kernel_init(uint32_t cpu_freq_hz) {
    /* 1. Set PendSV priority to lowest (0xFF) */
    SCB_SetPendSVPriorityLowest();

    /* 2. Keep SysTick OFF until kernel_start() */
    SysTick_Disable();

    kernel_cpu_freq  = cpu_freq_hz;
    task_count       = 0;
    current_task_idx = 0;
    current_task     = 0;
    next_task        = 0;
    system_ticks     = 0;

    /* 3. Initialize the Idle Task */
    idle_tcb.id    = 0xFFFFFFFFu;
    idle_tcb.state = TASK_STATE_READY;
    idle_tcb.sp    = task_stack_init(kernel_idle_task, idle_stack, KERNEL_IDLE_STACK_SIZE);
}

int kernel_add_task(task_func_t task, uint32_t *stack_buffer, uint32_t stack_words) {
    if (task_count >= KERNEL_MAX_TASKS || !task || !stack_buffer) {
        return -1;
    }

    tcb_t *tcb = &task_table[task_count];
    tcb->id    = task_count;
    tcb->state = TASK_STATE_READY;
    tcb->sp    = task_stack_init(task, stack_buffer, stack_words);

    task_count++;
    return 0;
}

void kernel_yield(void) {
    schedule_next();
    if (next_task != current_task) {
        SCB_TriggerPendSV();
    }
}

void Systick_Handler(void) {
    system_ticks++;
    schedule_next();
    if (next_task != current_task) {
        SCB_TriggerPendSV();
    }
}

uint32_t kernel_get_ticks(void) {
    return system_ticks;
}

void kernel_start(void) {
    /* Determine the first task to run */
    current_task_idx = 0;
    schedule_next();
    current_task = next_task;

    /* Turn ON SysTick Timer for 1 ms */
    SysTick_Config(kernel_cpu_freq / KERNEL_TICK_HZ);

    /* Launch the initial task! */
    kernel_launch();
}
