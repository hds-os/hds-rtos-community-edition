// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Core @c Task abstraction: scheduling hooks, SVC handlers, and shared configuration.

#ifndef core_task_h
#define core_task_h

#include "../api/config.h"
#include "../common/statuses.h"
using Common::Status;

#include "../hal/hal_constants.h"
#if USE_KERNEL_STACK_PER_TASK
using HAL::TASK_KERNEL_STACK_SIZE;
#endif

#include "../hal/hal_types.h"
using HAL::stkptr_t;

#include "../hal/hal_config.h"

#include "stack.h"
#include "stack.inl"
#include "scheduler.h"
#include "task_prio.h"

#include "../timing/telemetry.h"
#include "../timing/time.h"

namespace Core {

    extern "C" void* switchContext(stkptr_t sp);
#if cfgUsePriorityInheritance
    class BaseMutex;
#endif

    typedef SingleLinkedListElem<Task*> Schedulable;

    /// @brief Lifecycle / queue status of a task control block.
    enum TaskStatus : uint8_t { BABY, READY, RUNNING, SUSPENDED, KILLED };

    /// @brief Reason a task is on the kernel timed-wait queue.
    enum class TimedWaitKind : uint8_t { none, period, sleep };

    /**
     * Strcture for the configuration of a task.
     * It is used to simplify the creation of tasks and the explosion of constructors with many parameters.
     * It also allows to easily add new configuration options in the future without changing the constructor
     */
    struct TaskConfig {
        uint8_t priority = DEFAULT_USER_TASK_PRIO_VALUE; ///< Base scheduling priority.

#if cfgUseTimesharing
        bool cooperative = false; ///< If true, allows timesharing (preempted by peers of the same priority when timeslice expires).
#endif

#if cfgUseTelemetry
        TaskTelemetry* telemetry = nullptr; ///< Optional execution-time statistics.
#endif

    };

    /// @brief Applies @c sanitizePriority() to @a cfg.priority.
    /// @param cfg Configuration to normalize.
    /// @return Updated copy.
    inline constexpr TaskConfig sanitizeConfig(TaskConfig cfg) {
        cfg.priority = sanitizePriority(cfg.priority);
        return cfg;
    }

    /// @brief Builds a @c TaskConfig with only priority set (other fields defaulted).
    /// @param prio Priority value (will still be sanitized by API layers as needed).
    /// @return Filled @c TaskConfig.
    static TaskConfig makeTaskCfg(uint8_t prio) {
        TaskConfig cfg{};
        cfg.priority = prio;
        return cfg;
    }

    /**
     * Class representing a task in the system.
     * Abstract class that contains the common functionality for all tasks.
     * Tasks are later to be derived into two types: periodic and sporadic.
     */
    class Task {
    public:
#if USE_KERNEL_STACK_PER_TASK
        /// @return Kernel-mode stack for this task when per-task kernel stacks are enabled.
        constexpr Stack* getKernelStack() const { return &krnlStack; }
#endif
        /// @return Intrusive scheduler node embedding @c this.
        constexpr Schedulable* getSchedulable() { return &schedulable; }

        /// @brief Stores the status the last SVC will report to the caller.
        void setSVCStatus(Status s) { svcStatus = s; }
        /// @return Result of the last SVC for this task.
        Status getSVCStatus() const { return svcStatus; }

        /// @brief Task body implemented by @c PeriodicTask / @c SporadicTask.
        virtual void run() = 0;

        /// @brief @c SVC::dispatch handler: yield / reschedule.
        static Status dispatch(void*);
        /// @brief @c SVC::exit handler: terminate the running task.
        static Status exit(void*);
        /// @brief @c SVC::startTask handler: @a p is @c Task* to start.
        static Status start(void*);
        /// @brief @c SVC::kill handler: @a p is @c Task* to kill (or running -> @c exit).
        static Status kill(void*);
        /// @brief Changes this task's priority via the syscall path.
        /// @param newPriority Requested priority.
        Status changePri(uint8_t newPriority);
        /// @brief @c SVC::changePri handler: @a p is @c SVCChangePri*.
        static Status changePri(void*);
        /// @brief @c SVC::sleep handler: @a p is @c SVCSleep*.
        static Status sleep(void*);

        /// @return Absolute kernel time this task waits until (timed-wait queue sort key).
        constexpr uint64_t getTimedWakeAt() const { return timedWakeAt; }
        /// @return Timed-wait reason, or @c none if not on the timed-wait queue.
        constexpr TimedWaitKind getTimedWaitKind() const { return timedWaitKind; }
        /// @brief Records timed-wait metadata before enqueue on the timing queue.
        void setTimedWait(uint64_t wakeAt, TimedWaitKind kind) {
            timedWakeAt = wakeAt;
            timedWaitKind = kind;
        }
        /// @brief Clears timed-wait metadata after wake or cancel.
        void clearTimedWait() { timedWaitKind = TimedWaitKind::none; }

        /// @return User stack region where the saved context lives.
        virtual Stack* getUserStack() const = 0;

        /// @return Current effective priority (may reflect inheritance).
        TaskPriority getCurPri() { return curPri; }

        /// @return Scheduling state (ready, running, blocked, killed).
        constexpr TaskStatus getStatus() const { return status; }

        /// @brief Updates scheduling state (scheduler and IPC code).
        void setStatus(TaskStatus s) { this->status = s; }

#if cfgUsePriorityInheritance
        /// @brief Records that this task now holds @a m (for inheritance bookkeeping).
        void newMutexAcquired(BaseMutex* m);
        /// @brief Raises this task to at least @a newPri when blocked on lower-priority work.
        void inheritPri(TaskPriority newPri);
        /// @brief Removes @a m and may drop inherited priority.
        void mutexReleased(BaseMutex* m);
#endif

#if cfgUseTimesharing
        /// @return True if this task allows timesharing (sharing its priority level cooperatively).
        bool isCooperative() const { return cooperative; }
#endif
#if cfgUseTelemetry
        /// @return Telemetry block attached at construction, or null.
        TaskTelemetry* getTelemetry() const { return telemetry; }

        /// @brief Attach or detach telemetry at runtime. Pass nullptr to disable collection.
        void setTelemetry(TaskTelemetry* t) { telemetry = t; }
#endif

    protected:
        /// @brief Base initialization from @a cfg (concrete tasks extend with stacks and timing).
        explicit Task(const TaskConfig& cfg = TaskConfig{})
            : schedulable(this), sp{}, curPri(cfg.priority), initPri(cfg.priority)
#if cfgUseTimesharing
              ,
              cooperative(cfg.cooperative)
#endif
#if cfgUseTelemetry
              ,
              telemetry(cfg.telemetry)
#endif
        {
            // Empty constructor body, all initialization is done in the initializer list
            this->status = TaskStatus::BABY; // Tasks start in baby state until explicitly started
        }

        // Friend functions that can acces the saved SP
        friend void HAL::initTaskContext(Task*, void*, size_t);
        friend void* switchContext(stkptr_t);
        /// @return Address of the saved PSP field in this TCB.
        stkptr_t* getSavedSP() { return &sp; }
        /// @brief Validates @a pri for syscall priority changes (overridden by special tasks).
        virtual bool checkPriority(uint8_t pri) { return (pri >= HIGHEST_USER_PRIO && pri <= LOWEST_USER_PRIO); }

    private:
        /// @brief Saved stack pointer for the user (or current) context at last switch.
        stkptr_t sp;
#if USE_KERNEL_STACK_PER_TASK
        /// @brief Dedicated kernel-mode stack for this task when per-task kernel stacks are enabled.
        StackMem<TASK_KERNEL_STACK_SIZE> krnlStack;
#endif
        /// @brief Status returned to the caller of the last SVC affecting this task.
        Status svcStatus = Status::ok;

        /// @brief Intrusive list node embedding @c this for the scheduler's ready queues.
        Schedulable schedulable;

        /// @brief Lifecycle / queue placement (ready, running, suspended, killed).
        TaskStatus status;

        /// @brief Absolute kernel time to wake when @c timedWaitKind is not @c none.
        uint64_t timedWakeAt = 0;
        /// @brief Why this task is blocked on the timed-wait queue.
        TimedWaitKind timedWaitKind = TimedWaitKind::none;

        /// @brief Effective scheduling priority (may reflect inheritance).
        TaskPriority curPri;
        /// @brief Priority set at task creation (baseline when inheritance unwinds).
        TaskPriority initPri;

#if cfgUsePriorityInheritance
        /// @brief Mutexes currently held; drives priority inheritance from waiters.
        SingleLinkedList<BaseMutex*> heldMutexes;
#endif

#if cfgUseTimesharing
        /// @brief If true, same-priority peers can preempt this task when its timeslice expires (allows timesharing).
        bool cooperative;
#endif
#if cfgUseTelemetry
        /// @brief Optional execution statistics; null if telemetry disabled for this task.
        TaskTelemetry* telemetry = nullptr;
#endif
    };

} // namespace Core

/// @brief C trampoline: entered in thread mode with PSP set up; calls @c Task::run then @c SysCalls::exit.
/// @param t Task whose @c run() to execute.
extern "C" void taskEntry(Core::Task* t);

#endif
