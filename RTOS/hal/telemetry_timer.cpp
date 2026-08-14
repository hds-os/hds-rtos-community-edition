// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "telemetry_timer.h"

#include "../api/config.h"
#include "../core/cpu_local.h"
#include "kernel_timer.h"

#if cfgUseTelemetryTimer
extern "C" {
    #include "device.h"
}
#endif

namespace HAL {
    namespace TelemetryTimer {
#if cfgUseTelemetryTimer
        namespace {
            static_assert(RTOS_KERNEL_TIM_CLOCK_HZ > 0U, "RTOS_KERNEL_TIM_CLOCK_HZ must be > 0");
            uint32_t lastCounter = 0;
            uint64_t wrapCount = 0;
            bool initialized = false;

            uint64_t timerTicksToUs(uint64_t ticks) {
                return ticks; // each counter tick is 1 us after prescaling
            }
        } // namespace
#endif

        void init() {
#if cfgUseTelemetryTimer
            KernelTimer::ensureRunning();

            lastCounter = KernelTimer::rawCnt();
            wrapCount = 0;
            initialized = true;
#endif
        }

        Time getTime() {
#if cfgUseTelemetryTimer
            if (!initialized)
                init();

            const uint32_t counter = RTOS_KERNEL_TIM->CNT;
            if (counter < lastCounter)
                wrapCount++;
            lastCounter = counter;

            const uint64_t ticks = (wrapCount << 32) | static_cast<uint64_t>(counter);

            Time now;
            now += timerTicksToUs(ticks);
            return now;
#else
            return CPULocal::getTiming()->getTime();
#endif
        }
    } // namespace TelemetryTimer
} // namespace HAL

namespace Core {
    Time telemetryNow() {
#if cfgUseTelemetry && cfgUseTelemetryTimer
        return HAL::TelemetryTimer::getTime();
#else
        return CPULocal::getTiming()->getTime();
#endif
    }
} // namespace Core
