// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef hal_device_h
#define hal_device_h

/// @brief The user must provide "rtos_device_config.h" on the include path.
/// It must #include the CMSIS family header for the target device (e.g. "stm32h7xx.h").
/// That header brings in all CMSIS definitions the kernel needs.
#include "rtos_device_config.h"

#ifdef DUAL_CORE
    #define NUM_OF_CORES 2
    #define CORE_ID_BITS 1
#else
    #define NUM_OF_CORES 1
    #define CORE_ID_BITS 0
#endif

static_assert(NUM_OF_CORES == (1 << CORE_ID_BITS), "NUM_OF_CORES must be equal to 2^CORE_ID_BITS");

#endif
