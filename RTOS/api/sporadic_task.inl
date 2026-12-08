// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Inline syscall wrappers for @c SporadicTask (included from @c sporadic_task.h).

#ifndef api_sporadic_task_inl_h
#define api_sporadic_task_inl_h

#include "../hal/hal_handlers.h"
#include "../hal/macros.h"
#include "../common/svc.h"
#include "../api/config.h"
#include "../core/param_struct.h"
using Core::SVCChangePri;
using Core::SVCSignalSporadic;
using Core::SVCWaitForEvent;

namespace Kernel {

    FORCE_INLINE Status SporadicTask::waitForMyEvent() {
        HAL::systemCall(toSVCNum(SVC::waitForMyEvent), nullptr);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SporadicTask::start() {
        HAL::systemCall(toSVCNum(SVC::startTask), this);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SporadicTask::changePri(uint8_t newPriority) {
        SVCChangePri params{.task = this, .newPriority = newPriority};
        HAL::systemCall(toSVCNum(SVC::changePri), &params);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SporadicTask::signal(eventmask_t mask) {
        SVCSignalSporadic p;
        p.mask = mask;
        p.task = this;
        HAL::systemCall(toSVCNum(SVC::signalSporadic), &p);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SporadicTask::waitForEvent(eventmask_t mask, Core::Event::MaskingMode mode) {
        SVCWaitForEvent p;
        p.task = this;
        p.mask = mask;
        p.mode = mode;
        HAL::systemCall(toSVCNum(SVC::waitForEvent), &p);
        return KernelUtils::getSVCStatusOfRunning();
    }

} // namespace Kernel

#endif
