// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL startup: global init, dynamic IRQ registration, first task handoff, privilege mode.

#ifndef hal_init_h
#define hal_init_h

#include <cstdint>
using std::uint32_t;

#include "hal_types.h"
using HAL::IRQPriority;
using HAL::IVTEntry;

#include "macros.h"

namespace HAL {
    /// @brief Exposed function that initializes all HAL dependent resources and configs needed for the kernel to function
    void init();

    /// @brief Exposed function to dinamycally add user defined irq entries to the vector table and enable them
    void initIRQ(IVTEntry, IRQPriority, void (*)());

    /// @brief Function that prepares the hardware context for the first task and jumps to that task
    extern "C" NAKED void prepFirstTask(uint32_t, void*);

    /// @brief Function that sets the processor's privilge mode
    /// 0 for privileged mode, 1 for unprivileged mode
    extern "C" NAKED void setPrivUnprivMode(uint32_t);

}; // namespace HAL

#endif
