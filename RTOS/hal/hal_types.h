// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef hal_types_h
#define hal_types_h

#include "../api/config.h"

#include <cstdint>
using std::uint32_t;

#include <cstddef>
using std::size_t;

namespace HAL {
    /// @brief The type of the SVC entry
    typedef uint8_t svcnum_t;

    /// @brief The type of the stack pointer register
    typedef uint32_t stkptr_t;

    /// @brief The type of Vector Table entry
    typedef uint8_t IVTEntry;

    /// @brief The type of IRQ priority value
    typedef uint8_t IRQPriority;

} // namespace HAL

#endif
