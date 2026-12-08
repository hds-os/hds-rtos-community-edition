// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef kernel_sporadic_task_h
#define kernel_sporadic_task_h

#include "../sync/sporadic_task.h"

#include "../common/statuses.h"
using Common::Status;

#include "../api_imp/kernel.h"

#include "../hal/hal_types.h"
using HAL::IRQPriority;
using HAL::IVTEntry;

#include "runnable.h"

namespace Kernel {
    class SporadicTask;
}

namespace Core {
    template <IVTEntry, IRQPriority, void (*handler)(Kernel::SporadicTask**, eventmask_t*)> class Interrupt;

    class Stack;
} // namespace Core

namespace Kernel {

    /// @brief Parameters for configuring a sporadic (event-driven) task.
    struct SporadicParams : public Core::SporadicParams {
        /// @brief Events that can trigger activation.
        using Core::SporadicParams::mask;

        /// @brief How pending events are combined (AND or OR).
        using Core::SporadicParams::mode;
    };

    /// @brief Task activated when its event mask is signaled from ISRs or other tasks.
    class SporadicTask final : private Core::SporadicTask {
    public:
        /// @brief Creates a sporadic task bound to a runnable, stack, and event parameters.
        /// @param r Runnable whose activate() runs when events match; must outlive this task.
        /// @param s User stack for the task.
        /// @param sp Event mask and mode.
        /// @param cfg Optional task configuration (priority, etc.).
        SporadicTask(Runnable& r, Stack* s, const SporadicParams* sp, TaskConfig cfg = TaskConfig{})
            : runnable(r), usrStack(s), Core::SporadicTask(sp, sanitizeConfig(cfg)) {}

        /// @brief Status of the last system call for this task.
        using Core::Task::getSVCStatus;

#if cfgUseTelemetry
        /// @brief Attach or detach telemetry at runtime. Pass nullptr to pause collection.
        using Core::Task::setTelemetry;
        /// @brief Returns the current telemetry block, or nullptr if disabled.
        using Core::Task::getTelemetry;
#endif

        /// @brief Starts the task so it can run when its event is signaled.
        /// @return Status of the system call.
        Status start();

        /// @brief Changes this task's priority.
        /// @param newPriority New priority value.
        /// @return Status of the system call.
        Status changePri(uint8_t newPriority);

        /// @brief Signals events on this task; may activate it if it is waiting.
        /// @param mask Event bitmask to signal.
        /// @return Status of the system call.
        Status signal(eventmask_t mask = 1);

        /// @brief Blocks mid-activation until @a mask and @a mode are satisfied on this task's event.
        /// @param mask Bitmask for this wait only.
        /// @param mode AND/OR for this wait only.
        /// @return Status of the system call.
        Status waitForEvent(eventmask_t mask, Core::Event::MaskingMode mode);

    protected:
        /// @brief Task body: waits for events, then runs the runnable.
        virtual void run() override final;

        /// @brief Bitmask of currently pending signals for this task.
        using Core::SporadicTask::getPendingSignals;

    private:
        friend class SysCalls;
        template <IVTEntry, IRQPriority, void (*handler)(SporadicTask**, eventmask_t*)> friend class Core::Interrupt;

        /// @brief Core handle used when signaling from interrupt handlers.
        Core::SporadicTask* toCoreHandle() { return this; }

        /// @brief Blocks until the associated event is signaled.
        /// @return Success or an error status if the wait failed.
        Status waitForMyEvent();

        /// @brief User stack pointer for this task.
        Stack* getUserStack() const { return usrStack; }

        Stack* usrStack = nullptr;
        Runnable& runnable; ///< Must outlive this sporadic task.
    };
} // namespace Kernel

#include "sporadic_task.inl"

#endif
