// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef api_kernel_h
#define api_kernel_h

#include "../common/statuses.h"
using Common::Status;

#include "../core/interrupt.h"
#include "../timing/time.h"

using Core::pPrivilegedCall;

#include "../api_imp/kernel.h"

#include "sporadic_task.h"

namespace Kernel {

    /// @brief Registers an interrupt handler for a specific IVT entry and priority.
    /// @tparam e Interrupt vector table entry.
    /// @tparam p IRQ priority.
    /// @tparam h Interrupt handler function pointer.
    template <IVTEntry e, IRQPriority p, pInterruptHandler h> using Interrupt = Core::Interrupt<e, p, h>;

#if cfgUseTelemetry
    /// @brief Telemetry data for a task (response time, execution time statistics, etc.).
    using TaskTelemetry = Core::TaskTelemetry;
#endif

    /// @brief Task configuration: priority and optional features (timesharing, telemetry, MPU).
    struct TaskConfig : public Core::TaskConfig {
        /// @brief Task priority.
        using Core::TaskConfig::priority;

#if cfgUseTimesharing
        /// @brief Whether this task is cooperative (timesharing) with other tasks of the same priority.
        using Core::TaskConfig::cooperative;
#endif

#if cfgUseTelemetry
        /// @brief Pointer to telemetry structure for runtime statistics.
        using Core::TaskConfig::telemetry;
#endif

    };

    /// @brief Builds a TaskConfig with the given priority and default values for other fields.
    /// @param prio Task priority.
    /// @return Initialized task configuration.
    static TaskConfig makeTaskCfg(uint8_t prio) {
        TaskConfig cfg{};
        cfg.priority = prio;
        return cfg;
    }

    class SysCalls {
    public:
        /// @brief Dispatches the current task so the scheduler can run the next one.
        /// @return Status of the system call.
        static Status dispatch();

        /// @brief Stops the currently running task.
        /// @return Status of the system call.
        static Status exit();

        /// @brief Stops execution of the given task.
        /// @param task Task to kill.
        /// @return Status of the system call.
        static Status kill(Core::Task* task);

        /// @brief Runs a function in privileged mode during SVC handling.
        /// @param function Privileged call entry point.
        /// @param args Opaque argument passed to the function.
        /// @return Status of the system call.
        static Status callPriviliged(pPrivilegedCall function, void* args);

        /// @brief Blocks until @a time (relative to now or absolute since boot).
        /// @param time Sleep duration or absolute instant in microseconds.
        /// @param mode Relative (default) or absolute interpretation of @a time.
        /// @return Status of the system call.
        static Status sleep(Time time, SleepMode mode = SleepMode::relative);

        /// @brief Wakes a sporadic task from a privileged interrupt handler (must run in privileged mode).
        /// @param entry IVT entry associated with the interrupt.
        /// @param task Sporadic task to signal.
        /// @param mask Event bitmask to signal.
        /// @return Status of the system call.
        static Status ISRSporadicSignal(HAL::IVTEntry entry, SporadicTask* task, eventmask_t mask);
    };

} // namespace Kernel

#include "kernel.inl"

#endif
