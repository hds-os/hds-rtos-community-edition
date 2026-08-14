// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef hal_alarm_timer_h
#define hal_alarm_timer_h

#include "../api/config.h"
#include "../timing/time.h"

namespace HAL {
    namespace AlarmTimer {
        /// @brief Initializes the alarm timer. If the shared kernel timer peripheral is
        /// not yet running, starts it in free-running mode first.
        /// Configures capture/compare channel 1 for one-shot alarm interrupts and
        /// enables the update (overflow) interrupt for 64-bit time extension.
        void init();

        /// @brief Arms the alarm to fire after @a delta microseconds from now.
        /// If delta is 0 or the target has already passed, pends PendSV immediately.
        /// Clamped to half the 32-bit range to avoid modular-arithmetic ambiguity.
        /// @param delta Time from now until the alarm should fire (microseconds).
        void arm(uint32_t delta);

        /// @brief Disarms the alarm (disables CC1 interrupt). The timer keeps running.
        void disarm();

        /// @brief Returns the current hardware timer count in microseconds (32-bit, wraps at ~4295s).
        uint32_t now();

        /// @brief Returns monotonic kernel time in microseconds (64-bit wrap-extended CNT).
        uint64_t now64();

        /// @brief Called from the timer CC1 ISR. Clears the interrupt flag,
        /// sets timing pending, and pends PendSV.
        void handleIRQ();

        /// @brief Called from the timer update ISR when CNT wraps. Extends the 64-bit clock.
        void handleOverflow();
    } // namespace AlarmTimer
} // namespace HAL

#endif
