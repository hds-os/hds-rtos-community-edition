; HDS RTOS
; Copyright 2026 by HDS OS d.o.o.

; hal_handlers_iar.s
; Uses config from kernel/api/config.h via C preprocessor (single source of truth).
; IAR: Project Options -> Assembler -> General -> enable "Use C preprocessor" so #include and #if work.
;      Assembler include path already has RTOS\kernel so "api/config.h" is found.

#include "../../api/config.h"

        NAME hal_handlers_iar
        SECTION .text:CODE:NOROOT(2)
        THUMB

        EXTERN  SVC_Handler_C
        EXTERN  processPendingISRs
        EXTERN  switchContext
        EXTERN  HardFault_Handler_C
        EXTERN  UsageFault_Handler_C
        EXTERN  MemManage_Handler_C
        EXTERN  BusFault_Handler_C

        PUBLIC  SVC_Handler
        PUBLIC  PendSV_Handler
        PUBLIC  HardFault_Handler
        PUBLIC  UsageFault_Handler
        PUBLIC  MemManage_Handler
        PUBLIC  BusFault_Handler
        PUBWEAK Default_Handler

SVC_Handler:
        tst     lr, #4
        ite     eq
        mrseq   r2, msp
        mrsne   r2, psp

        ldr     r0, [r2, #0]      ; svcNum
        ldr     r1, [r2, #4]     ; svcArg

        b       SVC_Handler_C

; Fault handlers: load C handler address and branch to shared prologue
HardFault_Handler:
        ldr     r3, =HardFault_Handler_C
        b       fault_common
UsageFault_Handler:
        ldr     r3, =UsageFault_Handler_C
        b       fault_common
MemManage_Handler:
        ldr     r3, =MemManage_Handler_C
        b       fault_common
BusFault_Handler:
        ldr     r3, =BusFault_Handler_C
        b       fault_common
; Shared: r2 = active SP, r0 = stacked PC, r1 = exception number (xPSR[8:0]), then tail-call r3
fault_common:
        tst     lr, #4
        ite     eq
        mrseq   r2, msp
        mrsne   r2, psp
        ldr     r0, [r2, #24]     ; stacked PC
        ldr     r1, [r2, #28]     ; stacked xPSR
        ubfx    r1, r1, #0, #9    ; r1 = exception number
        bx      r3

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
        bne     pendsv_save_core
#endif
        vstmdb  r0!, {s16-s31}
#endif
pendsv_save_core:
        ; Save callee-saved + EXC_RETURN (lr) onto process stack
        stmdb   r0!, {r4-r11, lr}

        bl      switchContext

        ; switchContext returns the new stack pointer in r0
        ldr     r0, [r0]
        ; Restore integer regs + EXC_RETURN into lr
        ldmia   r0!, {r4-r11, lr}
#if cfgSaveFPs
#if cfgSaveUsedFPsOnly
        tst     lr, #0x10
        bne     pendsv_restore_done
#endif
        vldmia  r0!, {s16-s31}
#endif
pendsv_restore_done:
        msr     psp, r0
        isb

no_switch:
        bx      lr

Default_Handler:
        b       Default_Handler

        END
