// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c Scheduler::get / @c put / @c select and optional inheritance/timesharing helpers.

#include "scheduler.h"
#include "task.h"

namespace Core {

    Task* Scheduler::get() {
        while (true) {
            size_t prio = 0;
            if (!readyMask.getLSB(prio))
                return nullptr; // idle is always ready, should not happen

            Task* node = this->queues[prio].takeFromHead()->getElem();
            if (this->queues[prio].peekHead() == nullptr)
                readyMask.clearBit(prio);

            if (node->getStatus() == TaskStatus::KILLED) { // Skip killed tasks
                continue;
            }
            return node;
        }
    }

    void Scheduler::put(Task* task) {
        const uint8_t prio = task->getCurPri().value;
        this->queues[prio].insertAtTail(task->getSchedulable());
        readyMask.setBit(prio);
    }

    Task* Scheduler::select(Task* current, Task* resumed) {
        // If resumed task is killed, return current and do not put killed task in ready queue
        if (resumed->getStatus() == TaskStatus::KILLED) {
            return current;
        }
        if (current->getCurPri() >= resumed->getCurPri()) {
            this->put(resumed);
            return current;
        } else {
            this->put(current);
            return resumed;
        }
    }

#if cfgUsePriorityInheritance
    void Scheduler::priorityBoost(Task* t, uint8_t newPri) {
        uint8_t curPri = t->getCurPri().value;

        // Remove from old priority queue
        this->queues[curPri].remove(t->getSchedulable());
        if (this->queues[curPri].peekHead() == nullptr)
            readyMask.clearBit(curPri);

        // Add to new priority queue
        this->queues[newPri].insertAtTail(t->getSchedulable());
        readyMask.setBit(newPri);
    }
#endif

#if cfgUseTimesharing
    bool Scheduler::hasWaitingWithSamePrio(Task* t) const {
        return queues[t->getCurPri().value].peekHead() != nullptr;
    }
#endif

} // namespace Core
