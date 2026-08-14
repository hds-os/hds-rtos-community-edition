// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef kernel_periodic_task_h
#define kernel_periodic_task_h

#include "../timing/periodic_task.h"

#include "../common/statuses.h"
using Common::Status;

#include "../api_imp/kernel.h"

#include "runnable.h"

namespace Kernel {

    /// @brief Parameters for configuring a periodic task.
    struct PeriodicParams : public Core::PeriodicParams {
        /// @brief Time between consecutive activations.
        using Core::PeriodicParams::period;

        /// @brief Time of the first activation.
        using Core::PeriodicParams::activation;
    };

    /// @brief Task activated repeatedly on a fixed period from a given activation time.
    class PeriodicTask final : private Core::PeriodicTask {
    public:
        /// @brief Creates a periodic task bound to a runnable, stack, and timing parameters.
        /// @param r Runnable whose activate() runs each period; must outlive this task.
        /// @param s User stack for the task.
        /// @param pp Period and first activation time.
        /// @param cfg Optional task configuration (priority, etc.).
        PeriodicTask(Runnable& r, Stack* s, PeriodicParams* pp, TaskConfig cfg = TaskConfig{})
            : runnable(r), usrStack(s), Core::PeriodicTask(pp, sanitizeConfig(cfg)) {}

        /// @brief Status of the last system call for this task.
        using Core::Task::getSVCStatus;

#if cfgUseTelemetry
        /// @brief Attach or detach telemetry at runtime. Pass nullptr to pause collection.
        using Core::Task::setTelemetry;
        /// @brief Returns the current telemetry block, or nullptr if disabled.
        using Core::Task::getTelemetry;
#endif

        /// @brief Starts the task so it is scheduled according to its period and activation.
        /// @return Status of the system call.
        Status start();

        /// @brief Changes this task's priority.
        /// @param newPriority New priority value.
        /// @return Status of the system call.
        Status changePri(uint8_t newPriority);

    protected:
        /// @brief Task body: waits for each period and runs the runnable.
        virtual void run() override final;

    private:
        /// @brief Blocks until the next activation derived from period and activation time.
        /// @return Success or an error status if the wait failed.
        Status waitForNextPeriod();

        friend class SysCalls;
        /// @brief User stack pointer for this task.
        Stack* getUserStack() const { return usrStack; }

        Stack* usrStack = nullptr;
        Runnable& runnable; ///< Must outlive this periodic task.
    };
} // namespace Kernel

#include "periodic_task.inl"

#endif
