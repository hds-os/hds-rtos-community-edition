// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Core::Semaphore
// Core::Mutex

#include "sync.h"

#include "../core/scheduler_utils.h"
#include "../core/scheduler_utils.inl"

#include "../core/param_struct.h"

namespace Core {

    Status Semaphore::wait(void* sem) {
        Semaphore* self = static_cast<Semaphore*>(sem);
        if (--self->val < 0) {
            self->queue.insertAtTail(CPULocal::getRunning()->getSchedulable());
            SchedulerUtils::suspendRunning();
        }
        return Status::ok;
    }

    Status Semaphore::signal(void* p) {
        SVCSignalSem* params = static_cast<SVCSignalSem*>(p);
        Semaphore* self = params->sem;
        int n = params->n;
        while (n > 0 && self->val++ < 0) {
            n--;
            Task* t = self->queue.takeFromHead()->getElem();
            SchedulerUtils::preemptRunning(t);
        }
        self->val += n;

        return Status::ok;
    }

    Status Mutex::acquire(void* mx) {
        Mutex* self = static_cast<Mutex*>(mx);
        if (self->isLocked) {
            Task* running = CPULocal::getRunning();
            self->queue.insertAtTail(running->getSchedulable());
#if cfgUsePriorityInheritance
            newTaskWaiting(self, running->getCurPri());
#endif
            SchedulerUtils::suspendRunning();
        } else {
            self->isLocked = true;
            self->myHolder = CPULocal::getRunning();
#if cfgUsePriorityInheritance
            self->myHolder->newMutexAcquired(self);
#endif
        }
        return Status::ok;
    }

    Status Mutex::release(void* mx) {
        Mutex* self = static_cast<Mutex*>(mx);
        if (!self->isLocked || self->myHolder != CPULocal::getRunning())
            return Status::ownerOnly;
#if cfgUsePriorityInheritance
        self->myHolder->mutexReleased(self);
#endif
        if (self->queue.peekHead()) {
            Task* t = self->queue.takeFromHead()->getElem();
            self->myHolder = t;
#if cfgUsePriorityInheritance
            self->myHolder->newMutexAcquired(self);
            self->updateHighestWaitingPriority();
#endif
            SchedulerUtils::preemptRunning(t);
        } else {
            self->isLocked = false;
            self->myHolder = nullptr;
        }
        return Status::ok;
    }

#if cfgUsePriorityInheritance
    void Mutex::updateHighestWaitingPriority() {
        if (this->queue.peekHead() && this->highestWaitingPriority == this->myHolder->getCurPri()) {
            Schedulable* s = this->queue.getHead();
            this->highestWaitingPriority = TaskPriority(LOWEST_PRIO);
            while (s) {
                if (this->highestWaitingPriority < s->getElem()->getCurPri()) {
                    this->highestWaitingPriority = s->getElem()->getCurPri();
                }
                s = s->getNext();
            }
        } else if (this->queue.peekHead()) {
            this->myHolder->inheritPri(this->highestWaitingPriority);
        } else {
            // Reset to default lowest value since no task is waiting anymore
            this->highestWaitingPriority = TaskPriority(LOWEST_PRIO);
        }
    }

    bool Mutex::updateHighestWaitingPriority(TaskPriority newPri) {
        if (this->highestWaitingPriority < newPri) {
            this->highestWaitingPriority = newPri;
            if (this->myHolder->getCurPri() >= this->highestWaitingPriority)
                return false;
            this->myHolder->inheritPri(this->highestWaitingPriority);
            return true;
        }
        return false;
    }
#endif
} // namespace Core
