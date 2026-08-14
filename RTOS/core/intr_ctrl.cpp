// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c InterruptControl pending-bit and sporadic-dispatch implementation.

#include "intr_ctrl.h"

#include "../hal/hal_atomic.h"
#include "../hal/hal_proc.h"

#include "../sync/sporadic_task.h"

namespace Core {

    IVTEntry InterruptControl::getClearPendInterrupt() {
        for (uint32_t index = 0; index < SIZE_OF_ARRAY; index++) {
            if (bitVector[index]) {
                uint32_t bit = HAL::getMSB(bitVector[index]);
                HAL::atomicClearBit(&bitVector[index], bit);
                return static_cast<IVTEntry>(index * BITS_PER_ELEM + bit);
            }
        }
        return HAL::IVT_NONE;
    }

    void InterruptControl::setPendInterrupt(IVTEntry n) {
        if (n < HAL::FIRST_IRQ || n > HAL::LAST_IRQ)
            return;
        size_t index = n / BITS_PER_ELEM;
        size_t bit = n % BITS_PER_ELEM;
        HAL::atomicSetBit(&bitVector[index], bit);
    }

    void InterruptControl::setSporadicTaskEntry(IVTEntry index, SporadicTask* sp, eventmask_t mask) {
        if (index < HAL::FIRST_IRQ || index > HAL::LAST_IRQ)
            return;
        taskVector[index] = sp;
        maskVector[index] = mask;
    }

    void InterruptControl::handle() {
        int counter = 0;
        while (true) {
            HAL::IVTEntry e = getClearPendInterrupt();
            if (e == HAL::IVT_NONE)
                break;

            if (taskVector[e]) {
                taskVector[e]->signalFromISR(maskVector[e]);
            }

            if (++counter > USED_VECTORS) {
                // This should never happen, but if it does, we break to avoid an infinite loop
                break;
            }
        }
    }

} // namespace Core
