/* HDS RTOS
 * Copyright 2026 by HDS OS d.o.o.
 */

#include "../../api/config.h"

.syntax unified
.thumb

.section .text

.global SVC_Handler
.global PendSV_Handler
.global HardFault_Handler
.global UsageFault_Handler
.global MemManage_Handler
.global BusFault_Handler
.weak Default_Handler

/* External C functions */
.extern SVC_Handler_C
.extern processPendingISRs
.extern switchContext
.extern HardFault_Handler_C
.extern UsageFault_Handler_C
.extern MemManage_Handler_C
.extern BusFault_Handler_C

.thumb_func
.type SVC_Handler, %function
SVC_Handler:
    tst     lr, #4
    ite     eq
    mrseq   r2, msp
    mrsne   r2, psp

    ldr     r0, [r2, #0]      /* svcNum */
    ldr     r1, [r2, #4]      /* svcArg */

    b       SVC_Handler_C

/* Fault handlers: load C handler address and branch to shared prologue */
.thumb_func
.type HardFault_Handler, %function
HardFault_Handler:
    ldr     r3, =HardFault_Handler_C
    b       fault_common
.thumb_func
.type UsageFault_Handler, %function
UsageFault_Handler:
    ldr     r3, =UsageFault_Handler_C
    b       fault_common
.thumb_func
.type MemManage_Handler, %function
MemManage_Handler:
    ldr     r3, =MemManage_Handler_C
    b       fault_common
.thumb_func
.type BusFault_Handler, %function
BusFault_Handler:
    ldr     r3, =BusFault_Handler_C
    b       fault_common
/* Shared: r2 = active SP, r0 = stacked PC, r1 = exception number (xPSR[8:0]), then tail-call r3 */
fault_common:
    tst     lr, #4
    ite     eq
    mrseq   r2, msp
    mrsne   r2, psp
    ldr     r0, [r2, #24]     /* stacked PC */
    ldr     r1, [r2, #28]     /* stacked xPSR */
    ubfx    r1, r1, #0, #9    /* r1 = exception number */
    bx      r3

.thumb_func
.type PendSV_Handler, %function
PendSV_Handler:
    push    {lr}
    bl      processPendingISRs
    pop     {lr}

    cmp     r0, #0
    beq     no_switch

    mrs     r0, psp

#if cfgSaveFPs
#if cfgSaveUsedFPsOnly
    tst     lr, #0x10
    bne     1f
#endif
    vstmdb  r0!, {s16-s31}
1:
#endif
    /* Save callee-saved + EXC_RETURN (lr) onto process stack */
    stmdb   r0!, {r4-r11, lr}

    bl      switchContext

    /* switchContext returns the new stack pointer in r0 */
    ldr     r0, [r0]
    /* Restore integer regs + EXC_RETURN into lr */
    ldmia   r0!, {r4-r11, lr}
#if cfgSaveFPs
#if cfgSaveUsedFPsOnly
    tst     lr, #0x10
    bne     2f
#endif
    vldmia  r0!, {s16-s31}
2:
#endif
    msr     psp, r0
    isb

no_switch:
    bx      lr

.thumb_func
.type Default_Handler, %function
Default_Handler:
    b       Default_Handler

.size SVC_Handler, .-SVC_Handler
.size PendSV_Handler, .-PendSV_Handler
.size Default_Handler, .-Default_Handler
