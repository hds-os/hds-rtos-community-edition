/* HDS RTOS
 * Copyright 2026 by HDS OS d.o.o.
 */

#include "../../api/config.h"

.syntax unified
.thumb
.global prepFirstTask
.type   prepFirstTask, %function
.global setPrivUnprivMode
.type   setPrivUnprivMode, %function

.extern taskEntry
.extern __kernel_handler_stack_top

prepFirstTask:
    // r0 = bottom (PSP), r1 = initializerTask pointer

    // Restore MSP from vector table [0]
    ldr   r2, =0xE000ED08          // SCB->VTOR
    ldr   r2, [r2]                 // r2 = VTOR base address
    ldr   r2, [r2]                 // r2 = initial MSP from vectors[0]
    msr   msp, r2

    // Set PSP to task stack
    msr   psp, r0

    // CONTROL = 0x2: privileged thread mode + use PSP (ONLY for initializerTask, other tasks will be unprivileged)
    movs  r2, #2
    msr   control, r2
    dsb
    isb

    // Call taskEntry(initializerTask)
    mov   r0, r1                   // arg0 = initializerTask
    ldr   r1, =taskEntry
    bx    r1                       // never returns

setPrivUnprivMode:
    // R0 contains the desired mode: 0 for privileged, 1 for unprivileged
    // Read current CONTROL register
    mrs   r1, control
    // Clear the unprivileged bit (bit 0)
    bic   r1, r1, #1
    // Set the unprivileged bit if R0 is 1
    orr   r1, r1, r0
    // Write back to CONTROL register
    msr   control, r1
    dsb
    isb
    bx    lr

.size prepFirstTask, .-prepFirstTask
