// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Inline syscall wrappers for @c Semaphore and @c Mutex (included from @c sync.h).

#ifndef api_sync_inl_h
#define api_sync_inl_h

#include "../hal/hal_handlers.h"
#include "../hal/macros.h"
#include "../common/svc.h"
#include "../core/param_struct.h"
#include "../core/cpu_local.h"
using Core::SVCSignalSem;

namespace Kernel {

    FORCE_INLINE Status Semaphore::wait() {
        HAL::systemCall(toSVCNum(SVC::wait), this);
        return Core::CPULocal::getRunning()->getSVCStatus();
    }

    FORCE_INLINE Status Semaphore::signal(int n) {
        if (n <= 0)
            return Status::outOfRange;

        SVCSignalSem p;
        p.sem = this;
        p.n = n;
        HAL::systemCall(toSVCNum(SVC::signal), &p);
        return Core::CPULocal::getRunning()->getSVCStatus();
    }

    FORCE_INLINE Status Mutex::acquire() {
        HAL::systemCall(toSVCNum(SVC::acquire), this);
        return Core::CPULocal::getRunning()->getSVCStatus();
    }

    FORCE_INLINE Status Mutex::release() {
        HAL::systemCall(toSVCNum(SVC::release), this);
        return Core::CPULocal::getRunning()->getSVCStatus();
    }

} // namespace Kernel

#endif
