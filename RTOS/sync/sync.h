// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Core::Semaphore
// Core::Mutex

#ifndef core_sync_h
#define core_sync_h

#include "../api/config.h"
#include "../common/lists.h"
using namespace Common;

#include "../core/task.h"

#include "mutex_base.h"

namespace Core {

    /**
     * Standard Dijkstra's counting semaphore. Tasks block on wait when the counter reaches zero
     * and are woken in FIFO order when another task signals.
     */
    class Semaphore {
    public:
        /// @brief Constructs a semaphore with the given initial counter value.
        /// @param initVal Initial semaphore count
        constexpr Semaphore(unsigned initVal = 1) : val(initVal) {}

        /// @brief Decrements the semaphore, blocking if the counter is zero.
        Status wait() { return wait(this); };

        /// @brief Increments the semaphore, waking a waiting task if any.
        Status signal() { return signal(this); };

        /// @brief System call handler for wait.
        static Status wait(void*);

        /// @brief System call handler for signal.
        static Status signal(void*);

    private:
        /// @brief Current semaphore counter value
        int val = 0;
        /// @brief Queue of tasks waiting on this semaphore
        SingleLinkedList<Task*> queue;
    };

    /**
     * Binary semaphore for mutual exclusion. Supports optional priority inheritance
     * to prevent priority inversion.
     */
    class Mutex : public BaseMutex {
    public:
        Mutex() : isLocked(false) {}

        /// @brief Acquires the mutex, blocking if it is already held.
        Status acquire() { return acquire(this); }

        /// @brief Releases the mutex, waking the next waiting task if any.
        Status release() { return release(this); }

        /// @brief System call handler for acquire.
        static Status acquire(void*);

        /// @brief System call handler for release.
        static Status release(void*);

    private:
        /// @brief Whether the mutex is currently locked
        bool isLocked = false;
#if cfgUsePriorityInheritance
        /// @brief Recalculates the highest waiting priority by scanning the wait queue.
        void updateHighestWaitingPriority();

        /// @brief Updates the highest waiting priority with a new candidate priority.
        /// @param prio The priority of the new waiting task
        /// @return True if the highest waiting priority was updated
        bool updateHighestWaitingPriority(TaskPriority) override;
#endif
    };

} // namespace Core

#endif
