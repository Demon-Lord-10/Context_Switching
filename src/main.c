#include "clock.h"
#include "gpio.h"
#include "kernel.h"

uint32_t task1_stack[KERNEL_STACK_SIZE] __attribute__((aligned(8)));
uint32_t task2_stack[KERNEL_STACK_SIZE] __attribute__((aligned(8)));

void task1(void) {
    while (1) {
        // Task 1 work
        kernel_yield();
    }
}

void task2(void) {
    while (1) {
        // Task 2 work
        kernel_yield();
    }
}

int main(void) {
    Clock_Init_48MHZ();

    kernel_init(48000000u);

    kernel_add_task(task1, task1_stack, KERNEL_STACK_SIZE);
    kernel_add_task(task2, task2_stack, KERNEL_STACK_SIZE);

    kernel_start();

    while (1);
}
