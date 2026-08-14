// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Per-CPU kernel singletons: running task, scheduler, IRQ bookkeeping, timing, and SVC scratch.

#ifndef core_cpu_local_h
#define core_cpu_local_h

#include "../api/config.h"

#include "../hal/hal_types.h"
using HAL::svcnum_t;

#include "scheduler.h"
#include "intr_ctrl.h"

#include "../timing/timing.h"

#include "faults.h"

#include "../mpu/mpu_sections.h"

namespace Core {

    class Task;
    class SporadicTask;

    /**
     * CPULocal provides access to CPU-local kernel data, such as the currently running task, the scheduler, the
     * interrupt controller, and the timing module.
     */
    class CPULocal {
    public:
        /// @brief Zero-initializes kernel statics in NOLOAD sections; call once from @c launchKernel() before use.
        static void init();

        /// @return True after the kernel finished early startup (see @c setReady()).
        static bool isReady() { return kernelReady; }
        /// @brief Marks the kernel ready for normal operation after @c userMain() path setup.
        static void setReady() { kernelReady = true; }

        /// @return The task currently executing on this CPU (logical “running”).
        static inline Task* getRunning() { return runningTask; }

        /// @brief Sets the logical running task (updated around context switch).
        /// @param task New running task pointer.
        static inline void setRunning(Task* task) { runningTask = task; }

        /// @return Task chosen to run after the next context switch (may equal running until PendSV runs).
        static inline Task* getNextRunning() { return nextRunningTask; }

        /// @brief Sets the next-running task selected by the scheduler.
        /// @param task Task to run next after switch.
        static inline void setNextRunning(Task* task) { nextRunningTask = task; }

        /// @return This CPU's ready-queue scheduler instance.
        static Scheduler* getScheduler();

        /// @return Pending-IRQ / sporadic-task association controller for this CPU.
        static InterruptControl* getInterruptControl();

        /// @return Timing subsystem for this CPU (ticks, delays, etc.).
        static Timing* getTiming();

        /// @return Last fault snapshot for this CPU (written by fault handlers).
        static FaultInfo& getFaultInfo();

        /// @return Nesting level for kernel re-entry / critical sections (paired with spinlock on SMP).
        static inline int& getLockLevel() { return lockLevel; }

        /// @brief Scratch storage for the SVC number being dispatched on this CPU.
        static inline svcnum_t& getSVCNum() { return svcNum; }
        /// @brief Scratch pointer to the SVC argument block (per-number structure in @c param_struct.h).
        static inline void*& getSVCArg() { return svcArg; }

#if cfgUseTimesharing
        /// @return Current task's time-slice deadline in kernel units (ticks or microseconds).
        static inline uint64_t getExpiration() { return expiration; }
        /// @brief Updates the time-slice deadline for the running task.
        /// @param kernelTime Absolute kernel time when the slice ends.
        static inline void setExpiration(uint64_t kernelTime) { expiration = kernelTime; }
    #if !cfgUseAlarmTiming
        /// @brief SysTick countdown to next timeslice check; reset on context switch (SysTick mode only).
        static uint32_t timesliceTicksRemaining;
    #endif
#endif
        /// @brief Set when the timing backend determined work is needed; cleared by PendSV before @c Timing::handle().
        static bool timingPending;
        /// @brief Set when an interrupt is pending and needs to be processed on the next yield (set by IRQ handlers,
        /// cleared by PendSV).
        static bool interruptPending;

    private:
        /// @brief Task currently executing on this CPU (logical running).
        static Task* runningTask;
        /// @brief Task selected to run after the next context switch (PendSV / equivalent).
        static Task* nextRunningTask;
        /// @brief Nesting depth for kernel critical sections and re-entry (paired with spinlocks on SMP).
        static int lockLevel;

        /// @brief SVC number scratch for the handler currently being dispatched on this CPU.
        static svcnum_t svcNum;
        /// @brief SVC argument block pointer (structure type depends on @a svcNum; see @c param_struct.h).
        static void* svcArg;

#if cfgUseTimesharing
        /// @brief Absolute kernel time when the running task's current time slice ends (timesharing only).
        static uint64_t expiration;
#endif

        /// @brief Lives in .bss (not NOLOAD) so startup zeros it before @c init().
        static bool kernelReady;
    };

} // namespace Core

#endif
