// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Inline definition of @c Stack::switchToKernelStack() (included from @c stack.h).

#ifndef core_stack_inl_h
#define core_stack_inl_h

#include "../hal/hal_config.h"

namespace Core {

    /// @note Must remain inlined.
    FORCE_INLINE
    void Stack::switchToKernelStack() {
    #if USE_KERNEL_STACK_PER_TASK
        switchToStack(CPULocal::getRunning()->getKernelStack());
    #elif NO_HARDWARE_KERNEL_STACK
        #error "Manual common stack in kernel not supported yet in Stack::switchToKernelStack()\n"
    #endif
    }

}

#endif
