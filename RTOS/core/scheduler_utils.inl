// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Inline bodies for @c SchedulerUtils (included after @c task.h).

#include "scheduler_utils.h"

#include "cpu_local.h"
#include "scheduler.h"
#include "task.h"

#include "../hal/hal_proc.h"

namespace Core {

    inline void SchedulerUtils::suspendRunning() {
        if (CPULocal::getRunning() == CPULocal::getNextRunning()) {
            CPULocal::getRunning()->setStatus(TaskStatus::SUSPENDED);
            CPULocal::setNextRunning(CPULocal::getScheduler()->get());
            CPULocal::getNextRunning()->setStatus(TaskStatus::RUNNING);
            HAL::setYieldPending();
        }
    }

    inline void SchedulerUtils::preemptRunning(Task* resumed) {
        Task* oldRunning = CPULocal::getNextRunning();
        Task* newRunning = CPULocal::getScheduler()->select(oldRunning, resumed);
        if (newRunning != oldRunning) {
            oldRunning->setStatus(TaskStatus::READY);
            newRunning->setStatus(TaskStatus::RUNNING);
            CPULocal::setNextRunning(newRunning);
            HAL::setYieldPending();
        }
    }

    inline void SchedulerUtils::preemptRunning() {
        Task* oldRunning = CPULocal::getNextRunning();
        if (CPULocal::getRunning() == oldRunning) {
            Task* newRunning = CPULocal::getScheduler()->putGet(oldRunning);
            if (newRunning != oldRunning) {
                oldRunning->setStatus(TaskStatus::READY);
                newRunning->setStatus(TaskStatus::RUNNING);
                CPULocal::setNextRunning(newRunning);
                HAL::setYieldPending();
            }
        }
    }

    inline void SchedulerUtils::preemptRunningFromISR(Task* resumed) {
        Task* oldRunning = CPULocal::getNextRunning();
        Task* newRunning = CPULocal::getScheduler()->select(oldRunning, resumed);
        if (newRunning != oldRunning) {
            oldRunning->setStatus(TaskStatus::READY);
            newRunning->setStatus(TaskStatus::RUNNING);
            CPULocal::setNextRunning(newRunning);
        }
    }

    inline void SchedulerUtils::preemptRunningFromISR() {
        Task* oldRunning = CPULocal::getNextRunning();
        if (CPULocal::getRunning() == oldRunning) {
            Task* newRunning = CPULocal::getScheduler()->putGet(oldRunning);
            if (newRunning != oldRunning) {
                oldRunning->setStatus(TaskStatus::READY);
                newRunning->setStatus(TaskStatus::RUNNING);
                CPULocal::setNextRunning(newRunning);
            }
        }
    }
} // namespace Core
