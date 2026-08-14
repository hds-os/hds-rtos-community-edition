// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL — Memory-dependent parts

#ifndef hal_mem_h
#define hal_mem_h

#include "../api/config.h"

namespace HAL {

    /// @brief Does nothing on this architecture
    inline void setMemoryContextKernel() {
        // Does nothing on this architecture
    }

    /// @brief Does nothing on this architecture
    inline void setMemoryContextTask() {
        // Does nothing on this architecture
    }

} // namespace HAL

#endif
