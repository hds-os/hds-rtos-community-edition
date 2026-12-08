// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "event.h"

#include "../core/scheduler_utils.h"
#include "../core/scheduler_utils.inl"

#include "sporadic_task.h"

#include "../core/cpu_local.h"
#include "../hal/telemetry_timer.h"

namespace Core {

    void Event::wait(eventmask_t signals) { waitInternal(signals, myMode, WaitKind::activation); }

    void Event::waitResume(eventmask_t signals, MaskingMode mode) {
        waitInternal(signals, mode, WaitKind::resume);
    }

    void Event::waitInternal(eventmask_t signals, MaskingMode mode, WaitKind kind) {
        if (isComplete(signals, mode)) {
            mySignals = myWaitingSignals = 0;
#if cfgUseTelemetry
            if (kind == WaitKind::activation) {
                auto p = myOwner->getTelemetry();
                if (p)
                    telemetryStartActivation(p, telemetryNow());
            }
#endif
        } else {
            isWaiting = true;
            myWaitingSignals = signals;
            myWaitingMode = mode;
            waitKind = kind;
            SchedulerUtils::suspendRunning();
        }
    }

    void Event::wakeOwner(eventmask_t signalsJustSent, bool fromIsr) {
        if (waitKind == WaitKind::activation) {
            myOwner->setPendingSignal(signalsJustSent);
#if cfgUseTelemetry
            auto p = myOwner->getTelemetry();
            if (p)
                telemetryStartActivation(p, telemetryNow());
#endif
        }
        isWaiting = false;
        waitKind = WaitKind::none;
        mySignals = myWaitingSignals = 0;

        if (fromIsr)
            SchedulerUtils::preemptRunningFromISR(myOwner);
        else
            SchedulerUtils::preemptRunning(myOwner);
    }

    void Event::signal(eventmask_t signals) {
        mySignals |= signals;
        if (isWaiting && isComplete(myWaitingSignals, myWaitingMode))
            wakeOwner(signals, false);
    }

    void Event::signalFromISR(eventmask_t signals) {
        mySignals |= signals;
        if (isWaiting && isComplete(myWaitingSignals, myWaitingMode))
            wakeOwner(signals, true);
    }

} // namespace Core
