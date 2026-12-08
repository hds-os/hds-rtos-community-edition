// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Inline syscall wrappers for @c SysCalls (included from @c kernel.h).

#ifndef api_kernel_inl_h
#define api_kernel_inl_h

#include "../hal/hal_handlers.h"
#include "../hal/macros.h"
#include "../common/svc.h"
#include "../core/param_struct.h"
using Core::SVCCallPriviliged;
using Core::SVCSleep;

namespace Kernel {

    FORCE_INLINE Status SysCalls::dispatch() {
        HAL::systemCall(toSVCNum(SVC::dispatch), nullptr);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SysCalls::exit() {
        HAL::systemCall(toSVCNum(SVC::exit), nullptr);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SysCalls::kill(Core::Task* task) {
        if (task == nullptr)
            return Status::nullParam;

        HAL::systemCall(toSVCNum(SVC::kill), task);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SysCalls::callPriviliged(pPrivilegedCall function, void* args) {
        if (function == nullptr)
            return Status::nullParam;

        SVCCallPriviliged params{function, args};
        HAL::systemCall(toSVCNum(SVC::callPriviliged), &params);
        return KernelUtils::getSVCStatusOfRunning();
    }

    FORCE_INLINE Status SysCalls::sleep(Time time, SleepMode mode) {
        SVCSleep params{time, mode};
        HAL::systemCall(toSVCNum(SVC::sleep), &params);
        return KernelUtils::getSVCStatusOfRunning();
    }

} // namespace Kernel

#endif
