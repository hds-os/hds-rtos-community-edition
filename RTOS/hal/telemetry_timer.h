// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef hal_telemetry_timer_h
#define hal_telemetry_timer_h

#include "../timing/time.h"

namespace HAL {
    namespace TelemetryTimer {
        /// @brief Initializes the telemetry timestamp source (free-running, polling-only).
        /// @details Peripheral setup is done once by @c HAL::KernelTimer::ensureRunning()
        /// in @c HAL::init(). This only seeds telemetry's wrap-tracking state.
        void init();

        /// @brief Returns current telemetry time in microseconds from the dedicated timer.
        /// @details The 32-bit hardware counter is extended to 64 bits by counting wraps
        /// at each call (polling-only, no overflow interrupt). This is exact provided
        /// @c getTime() is called at least once per counter wrap (~71.6 min at a 1 us
        /// tick). The kernel samples telemetry on every context switch and activation,
        /// so this holds in practice; longer gaps would under-count wraps.
        /// @note Not reentrant: only call from task/SVC/PendSV context, never from the
        /// priority-0 alarm ISR (which never touches telemetry).
        Time getTime();
    } // namespace TelemetryTimer

} // namespace HAL

namespace Core {
    /// @brief Returns the timestamp source used by telemetry (dedicated timer or SysTick-based RTC).
    Time telemetryNow();
} // namespace Core

#endif
