// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief HAL compile-time switches (kernel stack model, HSEM IPI index).

#ifndef hal_hal_config
#define hal_hal_config

#include "../api/config.h"

#define NO_HARDWARE_KERNEL_STACK 0

#define USE_KERNEL_STACK_PER_TASK 0

#endif
