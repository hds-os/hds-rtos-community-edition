// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL numeric constants: exception return, context sizes, IVT bounds, NVIC priorities, tick clock.

#ifndef hal_hal_constants
#define hal_hal_constants

#include "hal_types.h"
#include "device.h"
#include "../api/config.h"

namespace HAL {
    /// @brief The initial exception return value for each task
    /// This way the hardware knows to use PSP and thread mode on taskEntry
    constexpr uint32_t INITIAL_EXCEPTION_RETURN_VALUE = 0xFFFFFFFD;

    /// @brief The minimal size of the task's context to be saved on psp
    /// (partially by hardware and partially by kernel)
    /// callerSaved (r0-r3,r12,lr,pc,xpsr) = 32B
    /// calleeSaved for SchedulerUtils (r4-r11, lr:=exception_return) = 40B (36 + 4 for alignemnt)
    constexpr size_t TASK_BASE_CONTEXT_SIZE = 72;

    /// @brief The size of the task's context to be saved on psp
    /// When using Floating point context (FPCA=1)
    /// (partially by hardware and partially by kernel)
    /// callerSaved (s0-s15, FPCSR, reserved for aligment) = 72B
    /// calleeSaved (s16-s31) = 64B
    constexpr size_t TASK_CONTEXT_WITH_FLOAT_SIZE = TASK_BASE_CONTEXT_SIZE + 136;

    /// @brief Minimal User Stack size (Must be greater than TASK_BASE_CONTEXT_SIZE)
    /// Idle task without optimizations uses 48B stack space on gcc
    constexpr size_t MIN_USER_STACK_SIZE =
    #if cfgUseFPs
        TASK_CONTEXT_WITH_FLOAT_SIZE;
    #else
        TASK_BASE_CONTEXT_SIZE;
    #endif

    /// @brief Special value: no interrupt
    /// It is okay to use entry 0 since that is used for initial stack only
    constexpr IVTEntry IVT_NONE = static_cast<IVTEntry>(0);

    /// @brief First IRQn that is available for user code changes
    constexpr IVTEntry FIRST_IRQ = 16;

    /// @brief The last external IRQn number from the selected CMSIS device header.
    /// Define RTOS_DEVICE_LAST_IRQn in rtos_device_config.h (e.g. FPU_IRQn for stm32f407xx).
#ifndef RTOS_DEVICE_LAST_IRQn
    #error "RTOS_DEVICE_LAST_IRQn must be defined in rtos_device_config.h"
#endif
    constexpr int LAST_DEVICE_IRQn = static_cast<int>(RTOS_DEVICE_LAST_IRQn);
    static_assert(LAST_DEVICE_IRQn >= 0, "RTOS_DEVICE_LAST_IRQn must be an external IRQn (>= 0)");

    /// @brief Last IVT entry available for user IRQ handlers.
    constexpr IVTEntry LAST_IRQ = static_cast<IVTEntry>(FIRST_IRQ + LAST_DEVICE_IRQn);

    /// @brief Total number of used vector table entries
    constexpr size_t USED_VECTORS = LAST_IRQ + 1;

    /// @brief Size of IVT aligned to the closest power of 2
    constexpr size_t IVT_SIZE = (USED_VECTORS <= 32)    ? 32
                                : (USED_VECTORS <= 64)  ? 64
                                : (USED_VECTORS <= 128) ? 128
                                                        : 256;

    /// @brief Max value of pirority for IRQs (in this case lowest priority)
    constexpr uint8_t MAX_IRQ_PRI = 13;
    /// @brief Min value of pirority for IRQs (in this case highest priority)
    constexpr uint8_t MIN_IRQ_PRI = 1;

#if !cfgUseAlarmTiming
    /// @brief SysTick period in microseconds (from @c cfgMicrosecondsPerTick).
    constexpr uint64_t MICROSECONDS_PER_TICK = cfgMicrosecondsPerTick;

    static_assert(MICROSECONDS_PER_TICK >= 100, "cfgMicrosecondsPerTick must be at least 100 us");
    static_assert(MICROSECONDS_PER_TICK <= 10000, "cfgMicrosecondsPerTick must be at most 10000 us (10 ms)");
    static_assert(1000000 % MICROSECONDS_PER_TICK == 0, "cfgMicrosecondsPerTick must divide 1 000 000 evenly");

    /// @brief Configured kernel tick frequency (Hz); SysTick reload uses CMSIS @c SystemCoreClock.
    constexpr uint32_t TICK_FREQUENCY_HZ = 1000000U / static_cast<uint32_t>(MICROSECONDS_PER_TICK);

    static_assert(MICROSECONDS_PER_TICK * TICK_FREQUENCY_HZ == 1000000,
                  "MICROSECONDS_PER_TICK must be consistent with TICK_FREQUENCY_HZ");
#endif
} // namespace HAL

#endif
