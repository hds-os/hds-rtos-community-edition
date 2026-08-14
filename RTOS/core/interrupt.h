// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Template IRQ registration and sporadic wake from ISR context.

#ifndef core_interrupt_h
#define core_interrupt_h

#include "cpu_local.h"

#include "../sync/event.h"

#include "../hal/hal_proc.h"
#include "../hal/hal_handlers.h"
#include "../hal/hal_types.h"
#include "../hal/hal_constants.h"
using HAL::FIRST_IRQ;
using HAL::IRQPriority;
using HAL::IVTEntry;
using HAL::LAST_IRQ;
using HAL::MAX_IRQ_PRI;
using HAL::MIN_IRQ_PRI;

#include "param_struct.h"

#include "../common/svc.h"
using Common::SVC;

#include "../api_imp/kernel.h"
using Kernel::KernelUtils;

#include "../api/sporadic_task.h"
using Kernel::SporadicTask;

namespace Core {

    /// @brief User IRQ callback: may set @c *task and @c *mask so the template ISR signals that sporadic task; leave
    /// @c *task null if the IRQ should not trigger a sporadic wake.
    typedef void (*pInterruptHandler)(Kernel::SporadicTask**, eventmask_t*);

    /**
     * Template class for user-defined interrupts.
     * The template parameters are:
     * - entry: the IVT entry number for the interrupt (must be between FIRST_IRQ and LAST_IRQ)
     * - priority: the priority of the interrupt (must be between MIN_IRQ_PRI and MAX_IRQ_PRI)
     * - handler: the user-defined interrupt handler function (must not be null)
     */
    template <IVTEntry IRQEntry, IRQPriority priority, pInterruptHandler handler> class Interrupt {
        static constexpr IVTEntry entry = IRQEntry + FIRST_IRQ;
        static_assert(entry >= FIRST_IRQ && entry <= LAST_IRQ, "Invalid IVT entry");
        static_assert(priority >= MIN_IRQ_PRI && priority <= MAX_IRQ_PRI, "Invalid IRQ priority");
        static_assert(handler != nullptr, "Interrupt handler cannot be null");

    public:
        /// @brief Registers this IRQ once via @c SVC::registerInterrupt.
        /// @return @c ok, @c alreadyRegistered if called twice, or another status from the SVC path.
        static inline Status registration() {
#if cfgUseIVTRelocation
            if (!registered()) {
                registered() = true;
                SVCRegisterInterrupt params;
                params.entry = entry;
                params.priority = priority;
                params.isr = &isr;
                HAL::systemCall(toSVCNum(SVC::registerInterrupt), &params);
                return KernelUtils::getSVCStatusOfRunning();
            }
            return Status::alreadyRegistered;
#else
    #warning                                                                                                           \
        "IVT relocation disabled: dynamic registration of user interrupts is not supported. To support user interrupts, enable IVT relocation in config.h and define _svector and _evector in the linker script to specify the flash IVT range to copy to RAM."
            return Status::noDynamicRegistration;
#endif
        }

    private:
        /// @brief Hardware ISR: runs @a handler, then may pend the kernel to signal @a task with @a mask.
        static void isr() {
            Kernel::SporadicTask* task = nullptr;
            eventmask_t mask = 1;
            handler(&task, &mask);
            if (task) {
                CPULocal::getInterruptControl()->setSporadicTaskEntry(entry, task->toCoreHandle(), mask);
                CPULocal::getInterruptControl()->setPendInterrupt(entry);
                CPULocal::interruptPending = true;
                HAL::setYieldPending();
            }
        }

        /// @return Per-instantiation “registered already” flag.
        static bool& registered() {
            static bool value = false;
            return value;
        }

        Interrupt() = delete;
    };

    /// @brief SVC implementation for @c SVC::registerInterrupt (@a p points to @c SVCRegisterInterrupt).
    Status registerInterrupt(void* p);
} // namespace Core

#endif
