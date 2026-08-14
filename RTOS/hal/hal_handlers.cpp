// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief SysTick tick, PendSV/SVC declarations, optional HSEM IPI IRQ handlers.
///
/// Fault handlers (HardFault, UsageFault, MemManage, BusFault) are implemented in asm
/// in compiler/iar/hal_handlers_iar.s and compiler/gcc/hal_handlers_gcc.S and tail-call
/// HardFault_Handler_C, UsageFault_Handler_C, MemManage_Handler_C, BusFault_Handler_C in faults.cpp

#include "hal_handlers.h"
#include "../core/task.h"

#include "../core/cpu_local.h"
using Core::CPULocal;

#include "../api/config.h"
#include "hal_config.h"

#include "macros.h"

extern "C" NAKED void SVC_Handler(void);

#if !cfgUseAlarmTiming
extern "C" void SysTick_Handler(void) {
    if (!CPULocal::isReady())
        return;
    CPULocal::getTiming()->tick();
}
#endif

extern "C" NAKED void PendSV_Handler(void);

// Fault handlers (HardFault, UsageFault, MemManage, BusFault) are implemented in asm
// in compiler/iar/hal_handlers_iar.s and compiler/gcc/hal_handlers_gcc.S and tail-call
// HardFault_Handler_C, UsageFault_Handler_C, MemManage_Handler_C, BusFault_Handler_C in faults.cpp

