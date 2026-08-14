// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "sporadic_task.h"

#include "../core/cpu_local.h"
#include "../core/param_struct.h"
#include "../hal/telemetry_timer.h"

namespace Core {

    Status SporadicTask::waitForMyEvent(void*) {
        Task* running = Core::CPULocal::getRunning();
        SporadicTask* st = static_cast<SporadicTask*>(running);

#if cfgUseTelemetry
        auto t = st->getTelemetry();
        if (t) {
            telemetryUpdateEndActivation(t, telemetryNow());
        }
#endif

        st->myEvent.wait();

        return Status::ok;
    }

    Status SporadicTask::signal(void* p) {
        SVCSignalSporadic* params = static_cast<SVCSignalSporadic*>(p);

        params->task->myEvent.signal(params->mask);

        return Status::ok;
    }

} // namespace Core
