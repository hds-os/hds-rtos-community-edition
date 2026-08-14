// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "../api/sporadic_task.h"

namespace Kernel {

    void SporadicTask::run() {
        while (this->waitForMyEvent() == Status::ok) runnable.activate();
    }

} // namespace Kernel
