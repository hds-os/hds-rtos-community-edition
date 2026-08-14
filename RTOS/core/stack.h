// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief User @c Stack descriptor and @c StackMem allocation (MPU pool vs static array).

#ifndef core_stack_h
#define core_stack_h

#include <cstddef>
#include <cstdint>
using std::size_t;

#include "../hal/hal_proc.h"
#include "../hal/hal_handlers.h"

#include "../hal/macros.h"
#include "../common/svc.h"
#include "../common/statuses.h"

extern "C" {
extern uint32_t __kernel_stack_pool_start;
extern uint32_t __kernel_stack_pool_end;
extern uint32_t __kernel_stack_pool_meta_start;
extern uint32_t __kernel_stack_pool_meta_end;
}

namespace Core {

    /**
     * Class Stack
     * Represents a stack region with its start address and size.
     */
    class Stack {
    public:
        /// @brief Captures the stack base and extent.
        /// @param startAddr Lowest address of the stack allocation (grows per HAL convention).
        /// @param size Size in bytes.
        constexpr Stack(void* startAddr, size_t size) : addr(startAddr), sz(size) {}

        /// @note Must remain inlined: called on paths that switch SP without a full frame.
        FORCE_INLINE
        /// @brief Switches to @a newStack using the HAL.
        /// @param newStack Target stack descriptor.
        static void switchToStack(Stack* newStack) { HAL::switchToStack(newStack->getAddr(), newStack->getSize()); }

        /// @note Must remain inlined.
        FORCE_INLINE
        /// @brief Switches to the kernel stack for the current CPU / task (HAL-specific).
        static void switchToKernelStack();

        /// @note Must remain inlined.
        FORCE_INLINE
        /// @brief Pops the stack pointer saved by a prior @c switchToKernelStack.
        static void popStack() { HAL::popSP(); }

        /// @return Lowest address of the stack region (HAL stack-growth convention).
        constexpr void* getAddr() const { return addr; }
        /// @return Stack region size in bytes.
        constexpr size_t getSize() const { return sz; }

    private:
        void* addr; ///< Base (lowest) address of the region.
        size_t sz;  ///< Region size in bytes.
    };

    /**
     * Different stack management strategies depending on whether MPU is used or not.
      - If MPU is used, stacks must be allocated from a special pool to ensure proper alignment and size.
      - If MPU is not used, stacks can be allocated as simple arrays on the task's memory region.
     */

    /**
     * StackMem class for representing task stacks when MPU is not used. The stack memory is allocated as a simple array
     * on the task's memory region. The constructor initializes the base Stack class with the address of the array and
     * its size.
     */
    template <size_t STACK_SIZE> class StackMem : public Stack {
        static_assert(STACK_SIZE >= HAL::MIN_USER_STACK_SIZE, "Stack size must be greater than MIN_USER_STACK_SIZE");

    public:
        /// @brief Binds this descriptor to the embedded @c stack array.
        constexpr StackMem() : Stack(stack, STACK_SIZE) {}

    private:
        /// @brief Statically allocated user stack storage.
        unsigned char stack[STACK_SIZE];
    };

} // namespace Core

#endif
