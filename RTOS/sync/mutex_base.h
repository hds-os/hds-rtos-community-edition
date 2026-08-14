// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef sync_mutex_base_h
#define sync_mutex_base_h

#include "../api/config.h"
#include "../common/lists.h"
using namespace Common;

#include "../core/task_prio.h"

namespace Core {

    /// @brief Distinguishes between local and shared mutexes for priority inheritance.
    enum MutexType : uint8_t { MUTEX, SHARED_MUTEX };

    class Task;
#if cfgUsePriorityInheritance
    class BaseMutex;
    typedef SingleLinkedListElem<BaseMutex*> Inheritable;
#endif

    /**
     * Abstract base class for mutexes. Provides the common interface and state for both local
     * and shared mutexes, including holder tracking, wait queues, and optional priority inheritance.
     */
    class BaseMutex {

    public:
#if cfgUsePriorityInheritance
        BaseMutex() : myHolder(nullptr), highestWaitingPriority(LOWEST_PRIO), inheritable(this) {}
#else
        BaseMutex() : myHolder(nullptr) {}
#endif

#if cfgUsePriorityInheritance
        /// @brief Gets the inheritable list element for priority inheritance tracking.
        constexpr Inheritable* getInheritable() { return &inheritable; }

        /// @brief Gets the highest priority among tasks waiting on this mutex.
        virtual TaskPriority getHighestWaitingPriority() const { return highestWaitingPriority; }
#endif

    protected:
#if cfgUsePriorityInheritance
        /// @brief Triggers priority inheritance when a new task starts waiting on a mutex.
        /// @param mutex The mutex being waited on
        /// @param prio The priority of the new waiting task
        static void newTaskWaiting(BaseMutex*, TaskPriority);

        /// @brief Updates the highest waiting priority when a new task waits on this mutex.
        /// @param prio The priority of the new waiting task
        /// @return True if the highest waiting priority was updated
        virtual bool updateHighestWaitingPriority(TaskPriority) = 0;

        /// @brief The highest priority among all tasks waiting on this mutex
        TaskPriority highestWaitingPriority;
#endif
        /// @brief The task currently holding this mutex
        Task* myHolder = nullptr;
        /// @brief Queue of tasks waiting to acquire this mutex
        SingleLinkedList<Task*> queue;

    private:
#if cfgUsePriorityInheritance
        /// @brief List element for tracking mutexes held by a task
        Inheritable inheritable;
#endif
    };

} // namespace Core

#endif
