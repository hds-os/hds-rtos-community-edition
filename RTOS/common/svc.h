// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief SVC (supervisor call), exception, and interrupt numeric codes used by the kernel.

#ifndef common_svc_h
#define common_svc_h

#include "../hal/hal_types.h"
using HAL::svcnum_t;

namespace Common {

    /// @brief Kernel supervisor-call and related numeric codes (dispatch table indices).
    enum class SVC : svcnum_t {
        unused, ///< Reserved; SVC 0 is not used.

        /// First inner (core) SVC invoked via SVC instruction.
        innerStart,
        innerSystemCallsStart = innerStart, ///< Start of inner system-call range.

        exit = innerSystemCallsStart, ///< Stop the current task.
        dispatch,                     ///< Explicit preemption: reschedule.
        startTask,                    ///< Build task context on stack and enqueue for scheduling.
        kill,                         ///< Remove the given task from the scheduler.
        changePri,                    ///< Change a task's priority (task and new priority in SVC args).
        waitForNextPeriod,            ///< Periodic task: block until next period.
        sleep,                        ///< Block until an absolute or relative time.
        waitForMyEvent,               ///< Sporadic task: block until required events complete.
        waitForEvent,                 ///< Sporadic task: block mid-activation on a mask and mode.
        signalSporadic,               ///< Software signal to a sporadic task's event set.
        wait,                         ///< Wait (decrement) on a semaphore.
        signal,                       ///< Signal (increment) a semaphore.
        acquire,                      ///< Acquire a mutex.
        release,                      ///< Release a mutex.
        registerInterrupt,            ///< Register user handler and priority for an IRQ slot.
        callPriviliged,             ///< Run a function in privileged mode during SVC handling.

        innerSystemCallsEnd, ///< End of inner system-call range.

        innerIRQsStart = innerSystemCallsEnd, ///< Start of inner IRQ-side operations.

        innerIRQsEnd, ///< End of inner IRQ-side range.

        innerExceptStart = innerIRQsEnd, ///< Start of inner exception-side operations.

        innerExceptEnd, ///< End of inner exception-side range.

        innerEnd = innerExceptEnd, ///< End of all inner kernel operations.

        limit = innerEnd, ///< One past the last valid SVC index (exclusive upper bound).
    };

    /// @brief Converts an SVC enumerator to its numeric supervisor-call number.
    /// @param s Enumerator value.
    /// @return Underlying `svcnum_t`.
    constexpr svcnum_t toSVCNum(Common::SVC s) {
        return static_cast<svcnum_t>(s);
    }

    /// @brief Whether a numeric SVC lies in the valid inner range (above unused, below limit).
    /// @param svcNum Raw supervisor-call number.
    /// @return True if in range.
    inline bool checkSVCNum(svcnum_t svcNum) {
        return (svcNum > toSVCNum(SVC::unused) && svcNum < toSVCNum(SVC::limit));
    }

} // namespace Common

#endif
