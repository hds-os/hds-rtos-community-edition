// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "../api/periodic_task.h"

namespace Kernel {

    void PeriodicTask::run() {
        while (this->waitForNextPeriod() == Status::ok) runnable.activate();
    }

} // namespace Kernel
