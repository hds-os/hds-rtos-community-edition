// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief SVC dispatch table, @c entry / @c exit glue around kernel stack and MPU, and handler registration.

#ifndef core_handlers_h
#define core_handlers_h

#include "../api/config.h"
#include "../common/statuses.h"
#include "../common/svc.h"
using namespace Common;

#include "../hal/macros.h"

#include "../hal/hal_proc.h"
#include "../hal/hal_mem.h"
#include "../hal/hal_types.h"
using HAL::IVTEntry;
using HAL::svcnum_t;

#include "task.h"
#include "stack.h"
#include "stack.inl"
#include "cpu_local.h"
#include "interrupt.h"

#include "../timing/periodic_task.h"

#include "../sync/sporadic_task.h"
#include "../sync/sync.h"

namespace Core {

    /// @brief Implements @c SVC::callPriviliged (@a arg -> @c SVCCallPriviliged).
    Status callPriviliged(void* arg);

    /// @brief Function pointer type stored in the SVC handler vector.
    typedef Status (*pSVCHandler)(void*);

    /**
     * Handlers class manages the handler vector table (HVT) for SVC calls and provides entry and exit procedures for
     * all system calls
     */
    class Handlers {
    public:
        /// @return Handler registered for @a s.
        static pSVCHandler getHandler(svcnum_t s) { return hvt[s]; }
        /// @brief Installs @a h for syscall number @a s.
        static void setHandler(svcnum_t s, pSVCHandler h) { hvt[s] = h; }

        /// @brief Dispatches to @c hvt[svcNum](arg).
        /// @param svcNum Active syscall index.
        /// @param arg Per-syscall parameter block.
        /// @return Handler status (stored on caller task by @c SVC_Handler_C).
        static Status call(svcnum_t svcNum, void* arg) { return hvt[svcNum](arg); }

        /// @brief Fills @c hvt with task/sync/IPC/MPU handlers before tasks run.
        static void initHandlers() {
            Handlers::setHandler(toSVCNum(SVC::dispatch), &Task::dispatch);
            Handlers::setHandler(toSVCNum(SVC::exit), &Task::exit);
            Handlers::setHandler(toSVCNum(SVC::startTask), &Task::start);
            Handlers::setHandler(toSVCNum(SVC::kill), &Task::kill);
            Handlers::setHandler(toSVCNum(SVC::changePri), &Task::changePri);
            Handlers::setHandler(toSVCNum(SVC::waitForNextPeriod), &PeriodicTask::waitForNextPeriod);
            Handlers::setHandler(toSVCNum(SVC::sleep), &Task::sleep);
            Handlers::setHandler(toSVCNum(SVC::waitForMyEvent), &SporadicTask::waitForMyEvent);
            Handlers::setHandler(toSVCNum(SVC::waitForEvent), &SporadicTask::waitForEvent);
            Handlers::setHandler(toSVCNum(SVC::signalSporadic), &SporadicTask::signal);
            Handlers::setHandler(toSVCNum(SVC::wait), &Semaphore::wait);
            Handlers::setHandler(toSVCNum(SVC::signal), &Semaphore::signal);
            Handlers::setHandler(toSVCNum(SVC::acquire), &Mutex::acquire);
            Handlers::setHandler(toSVCNum(SVC::release), &Mutex::release);
            Handlers::setHandler(toSVCNum(SVC::registerInterrupt), &registerInterrupt);
            Handlers::setHandler(toSVCNum(SVC::callPriviliged), &Core::callPriviliged);
        }

    private:
        static pSVCHandler hvt[toSVCNum(SVC::limit)];
    };

    /// @brief Kernel entry prologue for SVC, faults, and IRQ paths.
    /// @details Disables IRQs, applies kernel MPU if enabled, stores @a svcNum and @a svcArg in @c CPULocal (before any
    /// stack switch—arguments may live on the user PSP), switches to the kernel stack, then bumps lock level and takes
    /// the SMP spinlock. Callers and callees on this path must remain inlined until @c exit() balances the stack.
    /// @param svcNum Syscall or internal opcode being serviced.
    /// @param svcArg Pointer to parameter struct, or null.
    FORCE_INLINE
    void entry(svcnum_t svcNum, void* svcArg = nullptr) {
        // The order of these steps is important:
        // First, disable interrupts to prevent race conditions by the same processor:
        HAL::disableInterrupts();
// Setting the memory context must be executed with disabled interrupts,
// because it may include several settings of MPU that must be isolated:
        // Retrieving SVC arguments must take place before
        // changing the stack, becuase they may be taken from the user stack.
        // They must not be placed on stack, because the stack is changed.
        // This is why they are placed in CPULocal.
        CPULocal::getSVCNum() = svcNum;
        CPULocal::getSVCArg() = svcArg;

        // Switching to the kernel stack must be executed
        // in the kernel memory context, because it accesses
        // the protected memory (kernel stack).
        // In addition, the execution must not return from any function
        // calling this stack switch until the stack is popped back
        // (the enclosing and all invoked functions must be truly inlined)
        Stack::switchToKernelStack();

        // For entry to Core, acquire the spinlock for SMP
        // and keep the interrupts disabled
        CPULocal::getLockLevel() = 1;
    }

    /// @brief Kernel exit epilogue: drop lock, pop kernel stack under kernel MPU, restore task MPU, re-enable IRQs.
    FORCE_INLINE
    void exit() {
        // The order of these steps is important:
        // First, disable interrupts to prevent race conditions by the same processor:
        HAL::disableInterrupts();
        // Release the spinlock for SMP mutual exclusion:
        CPULocal::getLockLevel() = 0;
        // All these steps must be executed in the kernel memory context,
        // because they access kernel private data:
        // Switching to the task's stack must be executed
        // in the kernel memory context, because it accesses
        // the protected memory (kernel stack).
        // In addition, the execution must not return from any function
        // calling this stack switch until the stack is popped back
        // (the enclosing and all invoked functions must be truly inlined)
        Stack::popStack();
// Setting the memory context must be executed with disabled interrupts,
// because it may include several settings of MPU that must be isolated:
        // Finally, interrupts can be enabled:
        HAL::enableInterrupts();
    }

} // namespace Core

#endif
