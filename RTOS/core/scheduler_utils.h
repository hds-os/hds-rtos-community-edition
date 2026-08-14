// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Helpers that update @c nextRunning and pend PendSV for voluntary / timer / ISR wakeups.

#ifndef core_scheduler_utils_h
#define core_scheduler_utils_h

#include "../hal/macros.h"

namespace Core {

    class Task;

    /**
     * SchedulerUtils provides static methods for deciding the next running task in different scenarios:
     * - suspendRunning: Called when the currently running task gets suspended/blocked.
     * - preemptRunning(resumed): Called when a specific task becomes ready/resumes
     * (waken up by a semaphore signal or mutex release for example)
     * - preemptRunning(): Called when time quantum expires (Timer interrupt) -> Timesharing
     * - preemptRunningFromISR(resumed): Similar to preemptRunning but called from an ISR context.
     * (waken up by a timer interrupt for example)
     * - preemptRunningFromISR(): Similar to preemptRunning but called from an ISR context.
     */
    class SchedulerUtils {
    public:
        /// @brief Running task blocks; next task is taken from ready queues only (running not re-offered).
        FORCE_INLINE
        static void suspendRunning();

        /// @brief @a resumed became ready; pick between it and the current next-running and maybe pend switch.
        /// @param resumed Task that woke up.
        FORCE_INLINE
        static void preemptRunning(Task* resumed);

        /// @brief Timeslice or round-robin: re-queue running and maybe take another task at same priority.
        FORCE_INLINE
        static void preemptRunning();

        /// @brief ISR variant of @c preemptRunning(Task*) (does not call @c HAL::setYieldPending).
        /// @param resumed Task that became ready from interrupt context.
        FORCE_INLINE
        static void preemptRunningFromISR(Task* resumed);

        /// @brief ISR variant of no-arg @c preemptRunning().
        FORCE_INLINE
        static void preemptRunningFromISR();
    };

} // namespace Core

#endif
