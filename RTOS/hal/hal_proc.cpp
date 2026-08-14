// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c initTaskContext and (when IPC) HSEM lock helpers.

#include "hal_proc.h"

#include "hal_types.h"
#include "hal_constants.h"

#include "../core/task.h"

extern "C" void taskEntry(Core::Task*);

namespace HAL {
    void initTaskContext(Core::Task* task, void* stackAddr, size_t stackSize) {
        uint32_t* sp = reinterpret_cast<uint32_t*>(getBottom(stackAddr, stackSize));

        // Caller saved register context
        *(--sp) = 0x01000000;                            // xPSR (Thumb bit set)
        *(--sp) = reinterpret_cast<uint32_t>(taskEntry); // PC (task entry)
        *(--sp) = 0;                                     //? LR (LR if task entry finishes?)
        *(--sp) = 0;                                     // R12
        *(--sp) = 0;                                     // R3
        *(--sp) = 0;                                     // R2
        *(--sp) = 0;                                     // R1
        *(--sp) = reinterpret_cast<uint32_t>(task);      // R0 (argument, optional)

#if cfgSaveFPs && !cfgSaveUsedFPsOnly
        // If saving all FP registers, initialize them to a known value for debugging.
        for (int i = 0; i < 16; ++i) {
            *(--sp) = 0xF0000000 + i * 0x1111111; // S16-S31
        }
#endif

        *(--sp) = INITIAL_EXCEPTION_RETURN_VALUE; // LR value for exception return
        *(--sp) = 0xB0B0B0B0;                     // R11
        *(--sp) = 0xA0A0A0A0;                     // R10
        *(--sp) = 0x90909090;                     // R9
        *(--sp) = 0x80808080;                     // R8
        *(--sp) = 0x70707070;                     // R7
        *(--sp) = 0x60606060;                     // R6
        *(--sp) = 0x50505050;                     // R5
        *(--sp) = 0x40404040;                     // R4

        *(task->getSavedSP()) = reinterpret_cast<uint32_t>(sp);
    }

} // namespace HAL
