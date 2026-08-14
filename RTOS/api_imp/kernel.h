// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// Kernel API

#ifndef api_imp_kernel_h
#define api_imp_kernel_h

#include "../common/statuses.h"
using Common::Status;

#include "../core/cpu_local.h"
using Core::CPULocal;

#include "../core/task.h"

namespace Kernel {

    /// @brief Utilities used by kernel API wrappers (not a public surface by itself).
    class KernelUtils {
    public:
        /// @brief Returns the last system-call status for the task currently running on this CPU.
        /// @return SVC status from the running task's control block.
        FORCE_INLINE static Status getSVCStatusOfRunning() { return Core::CPULocal::getRunning()->getSVCStatus(); }
    };

} // namespace Kernel

#endif
