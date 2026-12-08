// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Timing::PeriodicTask

#include "periodic_task.h"

#include "../timing/timing.h"

#include "../core/cpu_local.h"
#include "../core/scheduler_utils.h"
#include "../core/scheduler_utils.inl"
#include "../hal/telemetry_timer.h"

namespace Core {

    PeriodicTask::PeriodicTask(PeriodicParams* pp, const TaskConfig& cfg)
        : myPeriod(usToKernelTime(pp->period)), Task(cfg) {
        myNextActivation = CPULocal::getTiming()->getNow() + usToKernelTime(pp->activation);
    }

    void PeriodicTask::skipElapsedPeriods(uint64_t now) {
        if (now < myNextActivation)
            return;

#if cfgUseTelemetry
        if (auto p = this->getTelemetry())
            telemetryDeadlineMiss(p);
#endif

        while (myNextActivation <= now)
            myNextActivation += myPeriod;
    }

    void PeriodicTask::advancePeriodAfterWake() {
        myNextActivation += myPeriod;
#if cfgUseTelemetry
        if (auto p = this->getTelemetry())
            telemetryStartActivation(p, telemetryNow());
#endif
    }

    Status PeriodicTask::waitForNextPeriod(void*) {
        Task* running = Core::CPULocal::getRunning();
        PeriodicTask* pt = static_cast<PeriodicTask*>(running);
        Timing* timing = Core::CPULocal::getTiming();
        const uint64_t now = timing->getNow();

#if cfgUseTelemetry
        auto t = pt->getTelemetry();
        if (t) {
            telemetryUpdateEndActivation(t, telemetryNow());
        }
#endif

        pt->skipElapsedPeriods(now);

        pt->setTimedWait(pt->getNextActivation(), TimedWaitKind::period);
        timing->addTimedWait(pt);
        Core::SchedulerUtils::suspendRunning();
        return Status::ok;
    }

}; // namespace Core
