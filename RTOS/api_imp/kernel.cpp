// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Kernel API implementation
#include "./kernel.h"

#include "../api/kernel.h"
#include "../hal/hal_constants.h"
#include "../hal/hal_proc.h"

namespace Kernel {

    Status SysCalls::ISRSporadicSignal(HAL::IVTEntry entry, SporadicTask* st, eventmask_t mask) {
        if (st == nullptr)
            return Status::nullParam;

        if (entry < HAL::FIRST_IRQ || entry > HAL::LAST_IRQ)
            return Status::outOfRange;
        CPULocal::getInterruptControl()->setSporadicTaskEntry(entry, st->toCoreHandle(), mask);
        CPULocal::getInterruptControl()->setPendInterrupt(entry);
        CPULocal::interruptPending = true;
        HAL::setYieldPending();

        return Status::ok;
    }

} // namespace Kernel
