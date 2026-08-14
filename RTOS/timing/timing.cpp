// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Timing::Timing

#include "../core/cpu_local.h"
#include "../core/task.h"
using Core::Schedulable;
using Core::Task;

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

    void Timing::addWaitingForPeriod(PeriodicTask* pt) {
        const uint64_t t = pt->getNextActivation();
        Schedulable* s = pt->getSchedulable();

        // TODO: If add next activation time already passed, leave the task in scheduler

        PeriodicTask* first = static_cast<PeriodicTask*>(this->waitingNextPeriod.peekHead());
        if (!first || first->getNextActivation() > t) {
            this->waitingNextPeriod.insertAtHead(s);
            // New head: the earliest pending activation changed, so reprogram the timing source.
#if cfgUseAlarmTiming
            this->armNextIfEarlier(t);
#else
            this->updateEarliestWakeup(t);
#endif
        } else {
            // Inserted after the head: earliest activation unchanged, no reprogramming needed.
            for (Schedulable* p = this->waitingNextPeriod.getHead(); p; p = p->getNext()) {
                Schedulable* n = p->getNext();
                if (!n || (static_cast<PeriodicTask*>(n->getElem()))->getNextActivation() > t) {
                    this->waitingNextPeriod.insertAfter(s, p);
                    break;
                }
            }
        }
    }

    void Timing::hWakeUpPeriodicTasks() {
        PeriodicTask* pt = static_cast<PeriodicTask*>(this->waitingNextPeriod.peekHead());
        while (pt && pt->getNextActivation() <= this->getNow()) {
            this->waitingNextPeriod.takeFromHead();
            pt->setNextActivation(this->getNow());
            SchedulerUtils::preemptRunningFromISR(pt);
            pt = static_cast<PeriodicTask*>(this->waitingNextPeriod.peekHead());
        }
#if cfgUseAlarmTiming
        if (pt)
            this->armNextIfEarlier(pt->getNextActivation());
#else
        if (pt) {
            this->updateEarliestWakeup(pt->getNextActivation());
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
