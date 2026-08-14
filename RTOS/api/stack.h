// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef api_stack_h
#define api_stack_h

#include <cstddef>
using std::size_t;

#include "../core/stack.h"

namespace Kernel {

    /// @brief User task stack allocation (MPU pool or static array); same as @c Core::StackMem.
    template <size_t N> using StackMem = Core::StackMem<N>;

} // namespace Kernel

#endif
