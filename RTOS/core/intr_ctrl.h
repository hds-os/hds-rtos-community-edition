// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Pending IRQ bits and associated sporadic tasks per CPU (drained from PendSV).

#ifndef core_intrctrl_h
#define core_intrctrl_h

#include <climits>

#include "../sync/event.h"

#include "../hal/hal_constants.h"
#include "../hal/hal_types.h"
using HAL::IVTEntry;
using HAL::USED_VECTORS;

namespace Core {

    class SporadicTask;

    /**
     * InterruptControl manages the pending interrupts and their corresponding sporadic tasksfor each CPU.
     * It provides methods for setting pending interrupts, associating sporadic tasks with interrupts, and handling
     * pending interrupts by signaling the corresponding sporadic tasks.
     */
    class InterruptControl {
    public:
        /// @brief Sets the pending bit for vector @a n (ignored if not a device IRQ range).
        /// @param n IVT index.
        void setPendInterrupt(IVTEntry n);

        /// @brief Associates a sporadic task and signal mask with an IRQ index for @c handle().
        /// @param index IVT index.
        /// @param sp Core sporadic handle (may be null to clear).
        /// @param mask Event mask passed to @c signalFromISR when the IRQ is handled.
        void setSporadicTaskEntry(IVTEntry index, SporadicTask* sp, eventmask_t mask);

        /// @brief Drains pending IRQs and signals linked sporadic tasks (called from PendSV path).
        void handle();

    private:
        friend class CPULocal;
        constexpr InterruptControl() {}

        /// @brief Clears and returns the highest-priority set pending IRQ index, or @c IVT_NONE.
        IVTEntry getClearPendInterrupt();

        // Bit vector to track pending interrupts, and corresponding vectors to track associated sporadic tasks and
        // their signal masks.
        static constexpr uint32_t BITS_PER_ELEM = sizeof(uint32_t) * CHAR_BIT;
        static constexpr uint32_t SIZE_OF_ARRAY = (USED_VECTORS + BITS_PER_ELEM - 1) / BITS_PER_ELEM;
        uint32_t bitVector[SIZE_OF_ARRAY] = {};
        SporadicTask* taskVector[USED_VECTORS] = {};
        eventmask_t maskVector[USED_VECTORS] = {};
    };
} // namespace Core

#endif
