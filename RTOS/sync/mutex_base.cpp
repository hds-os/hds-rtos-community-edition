// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "mutex_base.h"

#include "../core/task.h"

namespace Core {

#if cfgUsePriorityInheritance
    void BaseMutex::newTaskWaiting(BaseMutex* mx, TaskPriority newPri) {
        while (mx && mx->updateHighestWaitingPriority(newPri)) {
            break;
        }
    }
#endif

} // namespace Core
