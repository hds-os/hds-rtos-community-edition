// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Timing::PeriodicTask

#include "periodic_task.h"

#include "../core/cpu_local.h"
#include "../core/scheduler_utils.h"
#include "../core/scheduler_utils.inl"
#include "../hal/telemetry_timer.h"

namespace Core {

    PeriodicTask::PeriodicTask(PeriodicParams* pp, const TaskConfig& cfg)
        : myPeriod(usToKernelTime(pp->period)), Task(cfg) {
        myNextActivation = CPULocal::getTiming()->getNow() + usToKernelTime(pp->activation);
    }

    Status PeriodicTask::waitForNextPeriod(void*) {
        Task* running = Core::CPULocal::getRunning();
        PeriodicTask* pt = static_cast<PeriodicTask*>(running);

#if cfgUseTelemetry
        auto t = pt->getTelemetry();
        if (t) {
            telemetryUpdateEndActivation(t, telemetryNow());
        }
#endif

        Core::CPULocal::getTiming()->addWaitingForPeriod(pt);
        Core::SchedulerUtils::suspendRunning();
        return Status::ok;
    }

    void PeriodicTask::setNextActivation(uint64_t kernelTime) {
        if (myNextActivation + myPeriod <
            kernelTime) { // EXTREME deadline miss situation (The task did not even start between at least two activations)
            myNextActivation = kernelTime + myPeriod;
#if cfgUseTelemetry
            if (auto p = this->getTelemetry())
                telemetryDeadlineMiss(p);
#endif
        } else {
            myNextActivation += myPeriod;
        }
#if cfgUseTelemetry
        if (auto p = this->getTelemetry())
            telemetryStartActivation(p, telemetryNow()); // Task is ready for its activation
#endif
    }

}; // namespace Core
