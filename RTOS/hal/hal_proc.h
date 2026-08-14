// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL — Processor-dependent parts

#ifndef hal_proc_h
#define hal_proc_h

#include <cstdint>
using std::uint32_t;

#include <cstddef>
using std::size_t;

#include "macros.h"

#include "../api/config.h"
#include "hal_config.h"

#include "hal_constants.h"

extern "C" {
#include "device.h"
}

namespace Core {
    class Task;
}

namespace HAL {

    /// @brief Compute the bottom of the new stack and align it down to 8 bytes (AAPCS requirement)
    /// @warning Must be truely inlined!
    /// @param stackAddr Stack region base address.
    /// @param stackSize Stack size in bytes.
    /// @return Aligned bottom address of the stack.
    FORCE_INLINE
    uint32_t getBottom(void* stackAddr, size_t stackSize) {
        uint32_t bottom = reinterpret_cast<uint32_t>(stackAddr) + static_cast<uint32_t>(stackSize);
        bottom &= ~static_cast<uint32_t>(0x7U); // 8-byte alignment
        return bottom;
    }

    /// @brief Switches the current execution to the given new stack.
    /// Pushes the SP register to the bottom of the given stack.
    /// Then sets the SP register to the top of the new stack.
    /// @warning Must be truely inlined!
    /// @param newStackAddr New stack base.
    /// @param newStackSize New stack size in bytes.
    FORCE_INLINE
    void switchToStack(void* newStackAddr, size_t newStackSize) {
        // Does nothing on this architecture
        // The hardware automatically swithces stack to MSP in handler mode
    }

    /// @brief Switches the current execution to the previously used stack.
    /// Pops the SP register from the current stack.
    /// Does the reverse of switchToStack().
    /// @warning Must be truely inlined!
    FORCE_INLINE
    void popSP() {
        // Does nothing on this architecture
        // The hardware automatically swithces stack to MSP in handler mode
    }

    /// @brief Disables interrupts (at least those that use the kernel)
    /// This operation should be idempotent
    FORCE_INLINE
    void disableInterrupts() {
        // Does nothing on this architecture
        // Interrupts cannot interfere with kernel data since all the processing is delayed to pendSV
    }

    /// @brief Enables interrupts
    FORCE_INLINE
    void enableInterrupts() {
        // Does nothing on this architecture
        // Interrupts cannot interfere with kernel data since all the processing is delayed to pendSV
    }

    /// @brief Acquires the spinlock for SMP
    FORCE_INLINE
    void spinLockAcquire() {
    }

    /// @brief Releases the spinlock for SMP
    FORCE_INLINE
    void spinLockRelease() {
    }

    /// @brief Pends the interrupt responsible for context switch
    FORCE_INLINE
    void setYieldPending() {
        // Set PendSV pending bit
        SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;

        // ensure memory ops complete before exception
        __DSB();
        __ISB();
    }

    /// @brief Gets most signigicant set bit in a 32-bit word
    /// @param word Input word.
    /// @return Index of the MSB set (uses __CLZ).
    FORCE_INLINE
    uint8_t getMSB(uint32_t word) {
        return 31 - __CLZ(word);
    }

    /// @brief Function that sets the proccesor in low power mode and waits for interrupt
    FORCE_INLINE
    void hibernate() {
        __asm volatile("wfi");
    }

    /// @brief Function that initializes the user stack of a new task
    /// The task can start its execution as if it was stopped before and now resumed
    /// Sets up the Exception frame without floating point context
    /// Sets up the callee saved registered saved in context switch logic
    /// Saves the PSP in the task class
    /// @param task Task control block whose saved SP is written.
    /// @param stackAddr User stack base.
    /// @param stackSize User stack size in bytes.
    void initTaskContext(Core::Task* task, void* stackAddr, size_t stackSize);

} // namespace HAL

#endif
