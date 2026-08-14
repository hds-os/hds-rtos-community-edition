// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c registerInterrupt SVC backend.

#include "interrupt.h"

#include "../hal/hal_init.h"

namespace Core {
    Status registerInterrupt(void* p) {
        SVCRegisterInterrupt* params = reinterpret_cast<SVCRegisterInterrupt*>(p);
        HAL::initIRQ(params->entry, params->priority, params->isr);
        return Status::ok;
    }
} // namespace Core
