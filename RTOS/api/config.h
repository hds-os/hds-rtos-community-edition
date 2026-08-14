// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef common_config_h
#define common_config_h

/**
 * @file config.h
 * @brief Build-time kernel configuration (macros). See module @ref kernel_config.
 */

/**
 * @defgroup kernel_config Kernel build configuration
 * @brief All options are compile-time macros; values shown are the defaults in this tree.
 * @{
 */

/// Kernel timing backend selector (mutually exclusive modes).
/// 0 = SysTick periodic tick: kernel time in ticks; period is cfgMicrosecondsPerTick.
///     Periodic activations and timeslice (cfgUseTimesharing) are whole multiples of that period.
/// 1 = Hardware alarm timer (RTOS_KERNEL_TIM): kernel time in microseconds (64-bit),
///     one-shot CC interrupts armed to the next periodic activation or timeslice end.
/// Shares the kernel timer peripheral with cfgUseTelemetryTimer when both are enabled.
#define cfgUseAlarmTiming 0

#if !cfgUseAlarmTiming
    /// @brief CPU CLOCK frequency in Hz (used for SysTick config).
    /// @details This is used in hal init to set the systick frequency. If using CMSIS you can use SystemCoreClock,
    /// which matches the RCC configuration of the device. If not using CMSIS, set this to your CPU clock frequency.
    #define cfgCpuClockHz (SystemCoreClock) // if using CMSIS
    // #define cfgCpuClockHz 72000000 // for renode

    /// @brief SysTick period in microseconds (kernel tick duration).
    /// @details Valid range: 100 .. 10000 (100 us .. 10 ms). Must divide 1 000 000 evenly
    /// (e.g. 100, 200, 500, 1000, 2000, 5000, 10000).
    /// Periodic task periods and cfgTimeSlice are rounded to whole multiples of this value.
    #define cfgMicrosecondsPerTick 1000
#endif

/// Relocate the IVT to RAM so we can modify it at runtime (required for user defined IRQs).
/// @details If false, the IVT is used directly from flash and cannot be modified at runtime (no user defined IRQs).
/// If true, the IVT is copied from flash to RAM at startup and used from there; it can be modified at runtime (user
/// defined IRQs). If true, the user must define _svector and _evector symbols in the linker script to specify the range
/// of flash IVT entries to copy to RAM.
#define cfgUseIVTRelocation 1

/// Enable FPU so kernel HAL::init can initialize the FPU.
#define cfgUseFPs 1

#if cfgUseFPs
    /// Save and restore floating-point registers on context switch. If false, they are not saved or restored at all.
    #define cfgSaveFPs 1
#endif

#if cfgSaveFPs
    /// If FP state is saved at all, save/restore only registers that were used (target-specific).
    #define cfgSaveUsedFPsOnly 1
#endif

/// Tasks inherit priority when holding a mutex from tasks waiting on it.
#define cfgUsePriorityInheritance 0

/// Number of user-task priority levels.
/// Priorities remain contiguous and start at 1 (0 is kernel-reserved).
/// Valid range: 16..254 (highest user prio = 1, lowest user prio = cfgUserPriorityLevels).
#define cfgUserPriorityLevels 254

/// Time-sharing among tasks at the same priority.
#define cfgUseTimesharing 0
#if cfgUseTimesharing
    /// Time slice for time-sharing tasks.
    #define cfgTimeSlice 5_ms
#endif

/// Track mean/std/max/min execution time and deadline misses.
#define cfgUseTelemetry 0
#if cfgUseTelemetry
    /// Use a dedicated hardware timer (polling-only) as telemetry timestamp source.
    /// When disabled, telemetry timestamps use the SysTick-based software RTC.
    #define cfgUseTelemetryTimer 1
#endif

/** @} */

#endif
