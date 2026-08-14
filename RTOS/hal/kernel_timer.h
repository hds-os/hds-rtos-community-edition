// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef hal_kernel_timer_h
#define hal_kernel_timer_h

#include <cstdint>

#include "../api/config.h"

// Derived (not user config): RTOS_KERNEL_TIM is started when alarm timing or telemetry timer is on.
#if cfgUseAlarmTiming
    #define KERNEL_TIM_PERIPHERAL_USED 1
#elif cfgUseTelemetry
    #if cfgUseTelemetryTimer
        #define KERNEL_TIM_PERIPHERAL_USED 1
    #endif
#endif
#ifndef KERNEL_TIM_PERIPHERAL_USED
    #define KERNEL_TIM_PERIPHERAL_USED 0
#endif

namespace HAL {
    namespace KernelTimer {
#if KERNEL_TIM_PERIPHERAL_USED
        /// @brief Starts @c RTOS_KERNEL_TIM in free-running mode (1 us tick at default PSC).
        /// @details Idempotent: if the counter is already enabled, does nothing.
        /// Shared by the telemetry and alarm timer subsystems.
        void ensureRunning();

        /// @brief Returns the raw 32-bit hardware counter (microseconds at default PSC).
        uint32_t rawCnt();
#endif
    } // namespace KernelTimer
} // namespace HAL

#endif
