// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c Task SVC handlers and the @c taskEntry trampoline.

#include "task.h"

#include "scheduler_utils.h"
#include "scheduler_utils.inl"

#include "param_struct.h"
#include "cpu_local.h"

#include "../timing/timing.h"

#include "../api/kernel.h"
using Kernel::SysCalls;

#include "../sync/sync.h"

/// @brief Thread-mode entry: runs the task body then terminates via @c SysCalls::exit.
/// @param t Task to execute.
extern "C" void taskEntry(Core::Task* t) {
    t->run();
    SysCalls::exit();
    while (true);
}

namespace Core {

    Status Task::dispatch(void*) {
        SchedulerUtils::preemptRunning();
        return Status::ok;
    }

    Status Task::exit(void*) { // WARNING: This can cause problems if the task is holding any resources (mutexes) -> it
                               // should release them before exiting
        Task* current = CPULocal::getRunning();
        SchedulerUtils::suspendRunning();
        current->setStatus(TaskStatus::KILLED);
        return Status::ok;
    }

    Status Task::start(void* p) {
        Task* task = reinterpret_cast<Task*>(p);
        Stack* userStack = task->getUserStack();

        HAL::initTaskContext(task, userStack->getAddr(), userStack->getSize());

        task->setStatus(TaskStatus::BABY); // Set to baby to ensure the status isn't killed
        SchedulerUtils::preemptRunning(task);
        return Status::ok;
    }

    Status Task::kill(void* p) { // WARNING: This can cause problems if the task is holding any resources (mutexes) ->
                                 // it should release them before exiting
        Task* task = reinterpret_cast<Task*>(p);
        if (task == CPULocal::getRunning()) {
            return Task::exit(nullptr);
        }
        task->setStatus(TaskStatus::KILLED); // WE will skip KILLED tasks in the scheduler, so we can just set the
                                             // status to killed and not worry about removing it from the scheduler's
                                             // data structures (which can be complicated since we have multiple types
                                             // of schedulers and we want to avoid dynamic casts)
        return Status::ok;
    }

    // WARNING: Possible problem with shared mutexes and inheritance? -- Undefined behavior
    Status Task::changePri(void* arg) {
        SVCChangePri* params = reinterpret_cast<SVCChangePri*>(arg);
        Task* task = params->task;
        uint8_t np = params->newPriority;
        if (!task->checkPriority(np))
            return Status::outOfRange;

        TaskPriority newPri(np);
        TaskPriority oldInitPri = task->initPri;
        TaskPriority oldCurPri = task->curPri;

        task->initPri = newPri; // Set the new initial priority always

        // If the task currently uses its initial priority,
        // then also set the current pri to new value and dispatch
        // In other cases, do nothing since priority inheritance increased the current priority of this task
        if (newPri < oldInitPri && oldCurPri == oldInitPri) {
            task->curPri = newPri;
            Task::dispatch(nullptr);
        }
        // Set the current priority if new priority is higher priority
        else if (newPri > oldCurPri) {
            task->curPri = newPri;
        }

        return Status::ok;
    }

    Status Task::sleep(void* arg) {
        SVCSleep* params = reinterpret_cast<SVCSleep*>(arg);
        Task* running = CPULocal::getRunning();
        Timing* timing = CPULocal::getTiming();
        const uint64_t now = timing->getNow();
        uint64_t wakeAt;

        if (params->mode == SleepMode::absolute) {
            wakeAt = usToKernelTime(static_cast<uint64_t>(params->time));
        } else {
            const uint64_t delta = usToKernelTime(static_cast<uint64_t>(params->time));
            if (delta == 0)
                return Status::ok;
            if (now + delta < now)
                return Status::outOfRange;
            wakeAt = now + delta;
        }

        if (wakeAt <= now)
            return Status::ok;

        running->setTimedWait(wakeAt, TimedWaitKind::sleep);
        timing->addTimedWait(running);
        SchedulerUtils::suspendRunning();
        return Status::ok;
    }

#if cfgUsePriorityInheritance
    void Task::newMutexAcquired(BaseMutex* m) {
        heldMutexes.insertAtTail(m->getInheritable());
    }

    void Task::inheritPri(TaskPriority newPri) {
        if (this->curPri > newPri)
            return;
        if (this->status == TaskStatus::READY) {
            CPULocal::getScheduler()->priorityBoost(this, newPri.value);
        }

        // Current priority must be changed after priority boost in scheduler
        curPri = newPri;
    }

    void Task::mutexReleased(BaseMutex* m) {
        // Remove mutex from my held mutexes (in the same loop so it is more efficient)
        // Calculate new priority from remaining mutexes
        TaskPriority newPri = this->initPri;
        Inheritable* prev = nullptr;
        Inheritable* temp = this->heldMutexes.getHead();
        Inheritable* target = m->getInheritable();
        if (this->curPri <= m->getHighestWaitingPriority()) { // Possibly update priority only if releasing the mutex
                                                              // that could have made this task inherit curPri

            while (temp) {
                if (temp == target) {
                    Inheritable* next = temp->getNext();
                    this->heldMutexes.removeAfter(prev);
                    temp = next; // After target removal, prev next is what was target next
                } else {
                        if (auto p = temp->getElem()->getHighestWaitingPriority(); p > newPri) {
                        newPri = p;
                    }
                    prev = temp;
                    temp = temp->getNext();
                }
            }

            this->curPri = newPri;
        } else { // No update needed, so just remove from held mutexes list
            this->heldMutexes.remove(target);
        }
    }

#endif

} // namespace Core
