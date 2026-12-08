// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Timing::Timing

#include "../core/cpu_local.h"
#include "../core/task.h"
using Core::Schedulable;
using Core::Task;
using Core::TimedWaitKind;

#include "../timing/timing.h"
#include "../timing/periodic_task.h"
#include "../core/scheduler_utils.h"
#include "../core/scheduler_utils.inl"

#include "../api/config.h"

#include <cstdint>

#if cfgUseAlarmTiming
    #include "../hal/alarm_timer.h"
#endif

namespace Core {

#if !cfgUseAlarmTiming
    void Timing::updateEarliestWakeup(uint64_t nextActivationTick) {
        const uint64_t now = rtc;
        if (nextActivationTick <= now) {
            ticksUntilWakeup = 0;
            return;
        }
        ticksUntilWakeup = static_cast<uint32_t>(nextActivationTick - now);
    }

    void Timing::tick() {
        ++rtc;

        bool needsPend = false;

        if (ticksUntilWakeup == 0u || --ticksUntilWakeup == 0u) {
            needsPend = true;
        }

    #if cfgUseTimesharing
        if (!needsPend) {
            if (CPULocal::timesliceTicksRemaining > 0) {
                --CPULocal::timesliceTicksRemaining;
            }
            if (CPULocal::timesliceTicksRemaining == 0) {
                needsPend = true;
            }
        }
    #endif

        if (needsPend) {
            CPULocal::timingPending = true;
            HAL::setYieldPending();
        }
    }
#endif

    void Timing::addTimedWait(Task* task) {
        const uint64_t t = task->getTimedWakeAt();
        Schedulable* s = task->getSchedulable();

        Task* first = static_cast<Task*>(this->waitingTimed.peekHead());
        if (!first || first->getTimedWakeAt() > t) {
            this->waitingTimed.insertAtHead(s);
#if cfgUseAlarmTiming
            this->armNextIfEarlier(t);
#else
            this->updateEarliestWakeup(t);
#endif
        } else {
            for (Schedulable* p = this->waitingTimed.getHead(); p; p = p->getNext()) {
                Schedulable* n = p->getNext();
                if (!n || (static_cast<Task*>(n->getElem()))->getTimedWakeAt() > t) {
                    this->waitingTimed.insertAfter(s, p);
                    break;
                }
            }
        }
    }

    void Timing::hWakeTimedWaits() {
        Task* task = static_cast<Task*>(this->waitingTimed.peekHead());
        const uint64_t now = this->getNow();
        while (task && task->getTimedWakeAt() <= now) {
            this->waitingTimed.takeFromHead();
            const TimedWaitKind kind = task->getTimedWaitKind();
            task->clearTimedWait();
            if (kind == TimedWaitKind::period) {
                static_cast<PeriodicTask*>(task)->advancePeriodAfterWake();
            }
            SchedulerUtils::preemptRunningFromISR(task);
            task = static_cast<Task*>(this->waitingTimed.peekHead());
        }
#if cfgUseAlarmTiming
        if (task)
            this->armNextIfEarlier(task->getTimedWakeAt());
#else
        if (task) {
            this->updateEarliestWakeup(task->getTimedWakeAt());
        } else {
            ticksUntilWakeup = TICKS_DISABLED;
        }
#endif
    }

#if cfgUseAlarmTiming
    void Timing::armNextIfEarlier(uint64_t candidateTime) {
        const uint64_t now = HAL::AlarmTimer::now64();

        if (candidateTime >= armedUntil)
            return;

        armedUntil = candidateTime;

        if (candidateTime <= now) {
            HAL::AlarmTimer::arm(1);
            return;
        }

        const uint64_t delta64 = candidateTime - now;
        if (delta64 > 0x7FFFFFFFU)
            HAL::AlarmTimer::arm(0x7FFFFFFFU);
        else
            HAL::AlarmTimer::arm(static_cast<uint32_t>(delta64));
    }
#endif

#if cfgUseTimesharing
    void Timing::hTimesharing() {
        Task* running = CPULocal::getRunning();
        if (running != CPULocal::getNextRunning())
            return;
        if (!running->isCooperative() || getNow() < CPULocal::getExpiration())
            return;

        if (CPULocal::getScheduler()->hasWaitingWithSamePrio(running)) {
            SchedulerUtils::preemptRunningFromISR();
            return;
        }

        const uint64_t sliceEnd = getNow() + usToKernelTime(cfgTimeSlice);
        CPULocal::setExpiration(sliceEnd);
    #if cfgUseAlarmTiming
        this->armNextIfEarlier(sliceEnd);
    #else
        CPULocal::timesliceTicksRemaining = static_cast<uint32_t>(usToKernelTime(cfgTimeSlice));
    #endif
    }
#endif
} // namespace Core
