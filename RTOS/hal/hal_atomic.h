// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL:: atomic bit set/clear using exclusive load/store (LDREXB/STREXB).

#ifndef hal_hal_atomic
#define hal_hal_atomic

#include <cstdint>
extern "C" {
#include "device.h"
}
// CMSIS: __LDREXW, __STREXW, __CLZ, __CLREX

namespace HAL {

    /// @brief Atomically: set the given bit in the given 32-bit word
    /// PRE: word != nullptr
    /// @param word Target 32-bit word (volatile).
    /// @param bit Bit index 0..31.
    static inline void atomicSetBit(volatile uint32_t* word, uint32_t bit) {
        while (true) {
            uint32_t oldv = __LDREXW(word);

            uint32_t newv = oldv | (1u << bit);

            // Try to store; if interrupted / race, STREX fails -> loop
            if (__STREXW(newv, word) == 0u) {
                // Optional: ensure the set is visible before subsequent loads
                __DMB();
                return;
            }

            // TODO: Panic if repeated too many times! Is it realistic?
        }
    }

    /// @brief Atomically: clear the given bit in the given 32-bit word
    /// PRE: word != nullptr
    /// @param word Target 32-bit word (volatile).
    /// @param bit Bit index 0..31.
    static inline void atomicClearBit(volatile uint32_t* word, uint32_t bit) {
        while (true) {
            uint32_t oldv = __LDREXW(word);

            uint32_t newv = oldv & ~(1u << bit);

            // Try to store; if interrupted / race, STREX fails -> loop
            if (__STREXW(newv, word) == 0u) {
                // Optional: ensure the clear is visible before subsequent loads
                __DMB();
                return;
            }

            // TODO: Panic if repeated too many times! Is it realistic?
        }
    }
} // namespace HAL

#endif // hal_hal_atomic
