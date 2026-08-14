// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "event.h"

#include "../core/scheduler_utils.h"
#include "../core/scheduler_utils.inl"

#include "sporadic_task.h"

#include "../core/cpu_local.h"
#include "../hal/telemetry_timer.h"

namespace Core {

    void Event::wait(eventmask_t signals) {
        if (isComplete(signals)) {
            mySignals = myWaitingSignals = 0;
#if cfgUseTelemetry
            auto p = myOwner->getTelemetry();
            if (p)
                telemetryStartActivation(p, telemetryNow()); // Task is ready for its activation
#endif
        } else {
            isWaiting = true;
            myWaitingSignals = signals;
            SchedulerUtils::suspendRunning();
        }
    }

    void Event::signal(eventmask_t signals) {
        mySignals |= signals;
        if (isWaiting && isComplete(myWaitingSignals)) {
            myOwner->setPendingSignal(signals);
            isWaiting = false;
            mySignals = myWaitingSignals = 0;
#if cfgUseTelemetry
            auto p = myOwner->getTelemetry();
            if (p)
                telemetryStartActivation(p, telemetryNow()); // Task is ready for its activation
#endif
            SchedulerUtils::preemptRunning(myOwner);
        }
    }

    void Event::signalFromISR(eventmask_t signals) {
        mySignals |= signals;
        if (isWaiting && isComplete(myWaitingSignals)) {
            myOwner->setPendingSignal(signals);
            isWaiting = false;
            mySignals = myWaitingSignals = 0;
#if cfgUseTelemetry
            auto p = myOwner->getTelemetry();
            if (p)
                telemetryStartActivation(p, telemetryNow()); // Task is ready for its activation
#endif
            SchedulerUtils::preemptRunningFromISR(myOwner);
        }
    }

} // namespace Core
