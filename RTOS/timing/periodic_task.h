// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef timing_periodic_task_h
#define timing_periodic_task_h

#include "../core/task.h"

#include "../common/statuses.h"
using Common::Status;

#include "time.h"

#include "../core/cpu_local.h"

namespace Core {

    /**
     * Configuration parameters for a periodic task, specifying the period
     * and initial activation time.
     */
    struct PeriodicParams {
        /// @brief The period of the task
        Time period;
        /// @brief The initial activation time
        Time activation;

        PeriodicParams() : activation(0_us), period(1000_ms) {}
    };

    /**
     * Represents a periodic task that is activated at regular intervals. The task suspends itself
     * after each execution and is woken by the timing subsystem when its next period arrives.
     */
    class PeriodicTask : public Task {
    public:
        /// @brief Constructs a periodic task with the given parameters and task configuration.
        /// @param pp The periodic task parameters (period and activation time)
        /// @param cfg The task configuration
        PeriodicTask(PeriodicParams* pp, const TaskConfig& cfg = TaskConfig{});

        /// @brief Advances @c myNextActivation by one period after a period-timer wake; starts activation telemetry.
        void advancePeriodAfterWake();

        /// @brief Skips elapsed period boundaries and records a deadline miss when finishing late.
        /// @param now Current kernel time when entering @c waitForNextPeriod.
        void skipElapsedPeriods(uint64_t now);

        /// @brief Gets the next activation time for this periodic task (kernel units).
        constexpr uint64_t getNextActivation() const { return myNextActivation; }

        /// @brief System call handler for suspending the task until its next period.
        static Status waitForNextPeriod(void*);

    protected:
        virtual void run() = 0;

    private:
        /// @brief Period of the task in kernel units (from @c period at construction).
        uint64_t myPeriod;
        /// @brief The next scheduled activation (absolute kernel time)
        uint64_t myNextActivation;
    };

} // namespace Core

#endif
