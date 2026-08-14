// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL — System call/Exception/Interrupt handler-dependent parts

#ifndef hal_handlers_h
#define hal_handlers_h

#include <cstdint>
using std::uint32_t;
using std::uint8_t;

#include "hal_types.h"

#include "macros.h"

namespace HAL {

    /// @brief Does the system call (SVC)
    /// Arguments are passed via r0 (svcNum) and r1(arg)
    /// @warning Must be truely inlined!
    /// @param svcNum SVC number (r0).
    /// @param arg Pointer argument (r1).
    FORCE_INLINE
    void systemCall(svcnum_t svcNum, void* arg) {
        __asm volatile("mov r0, %0    \n"
                       "mov r1, %1    \n"
                       "svc #0\n"
                       :
                       : "r"(svcNum), "r"(arg)
                       : "r0", "r1", "memory");
    }

} // namespace HAL

#endif
