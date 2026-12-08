// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef timing_timing_h
#define timing_timing_h

#include "time.h"

#include "../common/lists.h"
using namespace Common;

#include "../hal/hal_constants.h"
#include "../hal/hal_proc.h"
#include "../hal/macros.h"

#if cfgUseAlarmTiming
    #include "../hal/alarm_timer.h"
#endif

namespace Core {

    class PeriodicTask;
    struct PeriodicParams;

    class CPULocal;

    /**
     * Manages the system real-time clock and periodic task scheduling. Tracks elapsed time
     * and wakes periodic tasks when their next activation is due.
     *
     * SysTick mode: time in kernel ticks (cfgMicrosecondsPerTick each). Alarm mode: time in microseconds (64-bit).
     */
    class Timing {
    public:
        /// @brief Returns the current kernel time in backend units (ticks or microseconds).
        uint64_t getNow() const {
#if cfgUseAlarmTiming
            return HAL::AlarmTimer::now64();
#else
            return rtc;
#endif
        }

        /// @brief Returns the current time since system start in microseconds.
        Time getTime() const {
#if cfgUseAlarmTiming
            return Time::fromMicroseconds(getNow());
#else
            return Time::fromMicroseconds(rtc * HAL::MICROSECONDS_PER_TICK);
#endif
        }

        /// @brief Returns the internal real-time clock in kernel units (alias of @c getNow()).
        uint64_t getTicks() const { return getNow(); }

        /// @brief Enqueues a task on the sorted timed-wait queue (period boundary or sleep).
        /// @param task Task with @c setTimedWait() already applied
        void addTimedWait(Task*);

#if !cfgUseAlarmTiming
        /// @brief Advances the real-time clock by one tick; pends PendSV only when timing work is needed.
        void tick();
#endif

        /// @brief Called from PendSV to wake periodic tasks and handle timesharing if enabled.
        void handle() {
#if cfgUseAlarmTiming
            armedUntil = UINT64_MAX;
#endif
            this->hWakeTimedWaits();

#if cfgUseTimesharing
            this->hTimesharing();
#endif
        }

#if cfgUseAlarmTiming
        /// @brief Arms the alarm if @a candidateTime is earlier than the currently armed event.
        /// @param candidateTime Absolute kernel time of a potential next event; @c UINT64_MAX is a no-op.
        void armNextIfEarlier(uint64_t candidateTime);
#endif

    protected:
        /// @brief Wakes tasks whose timed wait has expired (period or sleep).
        void hWakeTimedWaits();

#if cfgUseTimesharing
        /// @brief Handles timesharing by preempting tasks that have exceeded their time slice.
        void hTimesharing();
#endif

    private:
        friend class CPULocal;

#if !cfgUseAlarmTiming
        static constexpr uint32_t TICKS_DISABLED = 0xFFFFFFFFu;

        constexpr Timing() : rtc(0), ticksUntilWakeup(TICKS_DISABLED) {}

        /// @brief Arms SysTick countdown from absolute next activation tick.
        void updateEarliestWakeup(uint64_t nextActivationTick);

        /// @brief Real-time clock: kernel ticks since boot (incremented once per SysTick).
        uint64_t rtc;

        /// @brief SysTick countdown until next periodic wakeup; TICKS_DISABLED if none armed.
        volatile uint32_t ticksUntilWakeup;
#else
        constexpr Timing() {}

        /// @brief Absolute kernel time the alarm is armed for; @c UINT64_MAX if none.
        uint64_t armedUntil = UINT64_MAX;
#endif

        /// @brief Tasks waiting for a period boundary or a sleep deadline (sorted by @c Task::getTimedWakeAt()).
        SingleLinkedList<Task*> waitingTimed;
    };

} // namespace Core

#endif
