.syntax unified
.cpu cortex-m4
.thumb

.global execute_user_code
.type execute_user_code, %function

/*
 * void execute_user_code(uint32_t stack_pointer, uint32_t reset_handler)
 * r0: stack_pointer (MSP)
 * r1: reset_handler address
 */
execute_user_code:
    msr msp, r0       /* Set main stack pointer */
    isb               /* Instruction Synchronization Barrier */
    bx  r1            /* Branch to Application Reset Handler */

    .size execute_user_code, . - execute_user_code
    