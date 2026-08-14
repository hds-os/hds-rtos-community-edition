// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Fixed-priority ready queues plus a bitmask of non-empty priority levels.

#ifndef core_scheduler_h
#define core_scheduler_h

#include "../api/config.h"
#include "../common/lists.h"
#include "../common/bitvector.h"
using namespace Common;

#include "task_prio.h"

namespace Core {

    class Task;

    /**
     * Scheduler class manages the ready queues and implements the FPS (FIxed priority scheduling) policy.
     * It provides methods to get a task from the ready queue, put a task into the ready queue, and select between two
     * tasks to run next. The scheduler maintains an array of ready queues for each priority level and a bit vector to
     * track which priority levels have ready tasks.
     */
    class Scheduler {
    public:
        /// @brief Pops the highest-priority ready task, skipping @c KILLED entries.
        /// @return Next task or null if none (idle should be ready in a complete system).
        Task* get();

        /// @brief Enqueues @a task on its current priority list.
        /// @param task Task to make ready.
        void put(Task* task);

        /// @brief Chooses between @a current and @a resumed; the loser is re-queued.
        /// @param current Previously running task.
        /// @param resumed Task that became ready.
        /// @return Task that should run.
        Task* select(Task* current, Task* resumed);

        /// @brief @c put(current) then @c get() — used for round-robin within a priority.
        /// @param current Running task to re-queue.
        /// @return Next task to run.
        Task* putGet(Task* current) {
            this->put(current);
            return this->get();
        }

#if cfgUsePriorityInheritance
        /// @brief Moves @a task to priority @a newPri if it is already in a ready queue.
        void priorityBoost(Task* task, uint8_t newPri);
#endif

#if cfgUseTimesharing
        /// @return True if another task waits on the same numeric priority as @a t.
        bool hasWaitingWithSamePrio(Task* t) const;
#endif

    private:
        friend class CPULocal;
        /// @brief Default constructor; @c CPULocal owns the single scheduler instance per CPU.
        constexpr Scheduler() : queues{} {}

        /// @brief Ready queues indexed by priority (FIFO order within each level).
        SingleLinkedList<Task*> queues[LOWEST_PRIO + 1];
        /// @brief Bitmask: bit @e i set when @c queues[i] is non-empty.
        Common::BitVector<LOWEST_PRIO + 1> readyMask;
    };

} // namespace Core

#endif
