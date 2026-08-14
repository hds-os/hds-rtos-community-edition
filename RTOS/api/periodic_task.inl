// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Inline syscall wrappers for @c PeriodicTask (included from @c periodic_task.h).

#ifndef api_periodic_task_inl_h
#define api_periodic_task_inl_h

#include "../hal/hal_handlers.h"
#include "../hal/macros.h"
#include "../common/svc.h"
#include "../core/param_struct.h"
using Core::SVCChangePri;

namespace Kernel {

    FORCE_INLINE Status PeriodicTask::waitForNextPeriod() {
        HAL::systemCall(toSVCNum(SVC::waitForNextPeriod), nullptr);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status PeriodicTask::start() {
        HAL::systemCall(toSVCNum(SVC::startTask), this);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status PeriodicTask::changePri(uint8_t newPriority) {
        SVCChangePri params{.task = this, .newPriority = newPriority};
        HAL::systemCall(toSVCNum(SVC::changePri), &params);
        return KernelUtils::getSVCStatusOfRunning();
    }

} // namespace Kernel

#endif
