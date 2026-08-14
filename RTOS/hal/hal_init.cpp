// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL init and IRQ setup.

// todo: proveri hal da li je nesto device specific

#include "hal_init.h"
#include "hal_constants.h"
#include "../api/config.h"
#include "../core/interrupt.h"
#include "kernel_timer.h"
#include "telemetry_timer.h"
#if cfgUseAlarmTiming
    #include "alarm_timer.h"
#endif

using HAL::FIRST_IRQ;
using HAL::IVT_SIZE;
using HAL::USED_VECTORS;

extern "C" {
#include "device.h"
#if defined(__ICCARM__)
extern uint32_t __vector_table;
extern uint32_t __vector_table_end;
#else
extern uint32_t _svector;
extern uint32_t _evector;
#endif
}

extern "C" void Default_Handler(void);
extern "C" void HSEM1_IRQHandler(void);
extern "C" void HSEM2_IRQHandler(void);
extern "C" void SystemCoreClockUpdate(void) __attribute__((weak));
#if cfgUseAlarmTiming
extern "C" void RTOS_AlarmTimer_IRQHandler(void);
#endif

#if cfgUseIVTRelocation
alignas(IVT_SIZE * 4 > 128 ? IVT_SIZE * 4 : 128) static void (*ramVectors[USED_VECTORS])(void);

inline void cleanVectorCache(void* addr, size_t sizeBytes) {
    #if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
    if (SCB->CCR & SCB_CCR_DC_Msk)
        SCB_CleanDCache_by_Addr(static_cast<uint32_t*>(addr), static_cast<int32_t>(sizeBytes));
    #else
    (void)addr;
    (void)sizeBytes;
    #endif
}

void initVectorTable() {
    #if defined(__ICCARM__)
    const uint32_t* flashVT = &__vector_table;
    const uint32_t flashVTStart = reinterpret_cast<uint32_t>(&__vector_table);
    const uint32_t flashVTEnd = reinterpret_cast<uint32_t>(&__vector_table_end);
    #else
    const uint32_t* flashVT = &_svector;
    const uint32_t flashVTStart = reinterpret_cast<uint32_t>(&_svector);
    const uint32_t flashVTEnd = reinterpret_cast<uint32_t>(&_evector);
    #endif
    size_t count = (flashVTEnd - flashVTStart) / sizeof(uint32_t);
    if (count > USED_VECTORS)
        count = USED_VECTORS;

    for (size_t i = 0; i < count; i++) ramVectors[i] = reinterpret_cast<void (*)(void)>(flashVT[i]);
    for (size_t i = count; i < USED_VECTORS; i++) ramVectors[i] = Default_Handler;

    cleanVectorCache(ramVectors, USED_VECTORS * sizeof(void (*)(void)));
    __DSB();
    SCB->VTOR = reinterpret_cast<uint32_t>(ramVectors);
    __DSB();
    __ISB();
}
#endif

void initInterruptsAndPriorites() {
    if (SystemCoreClockUpdate)
        SystemCoreClockUpdate();

    const uint32_t lowest = (1u << __NVIC_PRIO_BITS) - 1u;
#if !cfgUseAlarmTiming
    SysTick_Config(cfgCpuClockHz / HAL::TICK_FREQUENCY_HZ);
    NVIC_SetPriority(SysTick_IRQn, 0);
#endif
    NVIC_SetPriority(SVCall_IRQn, lowest - 1);
    NVIC_SetPriority(PendSV_IRQn, lowest);
}

void initFPU() {
    SCB->CPACR |= (0xF << 20);
    __DSB();
    __ISB();
#if (__FPU_PRESENT == 1)
    FPU->FPCCR = FPU_FPCCR_ASPEN_Msk | FPU_FPCCR_LSPEN_Msk;
#endif
}

namespace HAL {
    void init() {
        __disable_irq();
#if cfgUseFPs
        initFPU();
#endif
#if cfgUseIVTRelocation
        initVectorTable();
#endif
        initInterruptsAndPriorites();
#if KERNEL_TIM_PERIPHERAL_USED
        HAL::KernelTimer::ensureRunning();
#endif
#if cfgUseTelemetry && cfgUseTelemetryTimer
        HAL::TelemetryTimer::init();
#endif
#if cfgUseAlarmTiming
        HAL::AlarmTimer::init();
    #if cfgUseIVTRelocation
        initIRQ(FIRST_IRQ + RTOS_ALARM_TIM_IRQn, 0, RTOS_AlarmTimer_IRQHandler);
    #endif
#endif
        __enable_irq();
    }

    void initIRQ(IVTEntry entry, IRQPriority priority, void (*isr)()) {
        IRQn_Type irqn = static_cast<IRQn_Type>(entry - FIRST_IRQ);
#if cfgUseIVTRelocation
        ramVectors[entry] = isr;
        cleanVectorCache(&ramVectors[entry], sizeof(void (*)(void)));
        __DSB();
#endif
        NVIC_SetPriority(irqn, priority);
        NVIC_ClearPendingIRQ(irqn);
        NVIC_EnableIRQ(irqn);
    }
} // namespace HAL
