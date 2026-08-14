// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Static storage and @c CPULocal::init placement-new for scheduler, IRQ control, and timing.

#include "cpu_local.h"
#include "../hal/hal_constants.h"
#include <cstdint>
#include <new>

namespace Core {

#if cfgUseTimesharing && !cfgUseAlarmTiming
    static_assert(static_cast<uint64_t>(cfgTimeSlice) % HAL::MICROSECONDS_PER_TICK == 0,
                  "cfgTimeSlice must be a whole number of SysTick periods");
#endif

    KERNEL_DATA_SECTION Task* CPULocal::runningTask = nullptr;
    KERNEL_DATA_SECTION Task* CPULocal::nextRunningTask = nullptr;
    KERNEL_DATA_SECTION int CPULocal::lockLevel = 0;

    KERNEL_DATA_SECTION svcnum_t CPULocal::svcNum{};
    KERNEL_DATA_SECTION void* CPULocal::svcArg = nullptr;

#if cfgUseTimesharing
    KERNEL_DATA_SECTION uint64_t CPULocal::expiration = 0;
    #if !cfgUseAlarmTiming
    KERNEL_DATA_SECTION uint32_t CPULocal::timesliceTicksRemaining = 0;
    #endif
#endif

    KERNEL_DATA_SECTION bool CPULocal::timingPending = false;
    KERNEL_DATA_SECTION bool CPULocal::interruptPending = false;

    // In .bss (no KERNEL_DATA_SECTION) — reliably zeroed by startup
    bool CPULocal::kernelReady = false;

    void CPULocal::init() {
        // Scalar statics in .kernel_data (NOLOAD) are not zeroed by startup.
        // Set them explicitly before anything in the kernel touches them.
        runningTask = nullptr;
        nextRunningTask = nullptr;
        lockLevel = 0;
        svcNum = {};
        svcArg = nullptr;

#if cfgUseTimesharing
    #if cfgUseAlarmTiming
        expiration = UINT64_MAX; // armed on first context switch
    #else
        expiration = 0;
        timesliceTicksRemaining = static_cast<uint32_t>(usToTicksCeil(cfgTimeSlice));
    #endif
#endif

        timingPending = false;
        interruptPending = false;

        // Static-local objects with constexpr constructors: the compiler
        // constant-initialises them (expects zeroed memory, emits no runtime
        // constructor).  Placement-new forces real construction here.
        new (getScheduler()) Scheduler();
        new (getInterruptControl()) InterruptControl();
        new (getTiming()) Timing();
        getFaultInfo() = FaultInfo{};
    }

    Scheduler* CPULocal::getScheduler() {
        static KERNEL_DATA_SECTION Scheduler instance;
        return &instance;
    }

    InterruptControl* CPULocal::getInterruptControl() {
        static KERNEL_DATA_SECTION InterruptControl interruptControl;
        return &interruptControl;
    }

    Timing* CPULocal::getTiming() {
        static KERNEL_DATA_SECTION Timing timing;
        return &timing;
    }

    FaultInfo& CPULocal::getFaultInfo() {
        static KERNEL_DATA_SECTION FaultInfo faultInfo = {};
        return faultInfo;
    }

} // namespace Core
