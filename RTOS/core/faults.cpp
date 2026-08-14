// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Fault classification, weak user hooks, @c FaultHandlerTask, and ARM fault C entry points.

#include "faults.h"
#include "cpu_local.h"

#include "../hal/hal_proc.h"
#include "../api/kernel.h"
using Kernel::SysCalls;

#include "../common/svc.h"
using Common::SVC;

#include "../mpu/mpu_sections.h"

/// @brief Optional user hook for thread-mode faults; override in application code.
extern "C" void userTaskFaultHandler(const Core::FaultInfo* faultInfo) __attribute__((weak));
/// @brief Optional user hook for faults in IRQ context.
extern "C" void userInterruptFaultHandler(const Core::FaultInfo* faultInfo) __attribute__((weak));
/// @brief Optional panic hook for unrecoverable kernel faults.
extern "C" void userPanicHandler() __attribute__((weak));

namespace Core {

    FaultHandlerTask* FaultHandlerTask::getInstance() {
        static KERNEL_DATA_SECTION FaultHandlerTask inst;
        return &inst;
    }

    void FaultHandlerTask::run() {
        if (userTaskFaultHandler) {
            userTaskFaultHandler(&CPULocal::getFaultInfo());
        } else { // Suspend the task if no user handler is defined, to avoid returning to the faulting context and
                 // causing another fault
            FaultInfo& faultInfo = CPULocal::getFaultInfo();
            if (faultInfo.context == FaultContext::task &&
                faultInfo.task) { // We dont need this if at all if we assume that this is a handler for task context
                                  // faults only, as it is now
                SysCalls::kill(faultInfo.task);
            }
        }

        SysCalls::exit();

        // should never get here
        while (true) {
            HAL::hibernate();
        }
    }

    namespace {
        void handleFault(FaultKind kind, uint32_t pc, uint32_t interruptNum) {
            // Populate FaultInfo in CPULocal
            FaultInfo& faultInfo = CPULocal::getFaultInfo();
            faultInfo.kind = kind;
            faultInfo.pc = pc;
            faultInfo.interruptNum = interruptNum;

            // Determine context
            if (isKernelExceptionContext(interruptNum)) {
                // Case 1: kernel exception context (SVC, PendSV, SysTick, ...)
                faultInfo.context = FaultContext::kernel;
                faultInfo.task = nullptr;

                if (userPanicHandler) {
                    userPanicHandler();
                } else {
                    // Kernel fault -> panic/hibernate
                    while (1) {
                        HAL::hibernate();
                    }
                }
            } else if (interruptNum == 0u) {
                // Case 2: thread mode (user task)
                faultInfo.context = FaultContext::task;
                faultInfo.task = CPULocal::getRunning();

                Task::start(FaultHandlerTask::getInstance());
            } else {
                // Case 3: user interrupt
                faultInfo.context = FaultContext::interrupt;
                faultInfo.task = nullptr;

                if (userInterruptFaultHandler) {
                    userInterruptFaultHandler(&faultInfo);
                } else if (userPanicHandler) {
                    userPanicHandler();
                } else {
                    // No user handler for interrupt faults, just hibernate
                    while (1) {
                        HAL::hibernate();
                    }
                }
            }
        }
    } // namespace

    extern "C" void HardFault_Handler_C(uint32_t pc, uint32_t interruptNum) {
        handleFault(FaultKind::hard, pc, interruptNum);
    }

    extern "C" void UsageFault_Handler_C(uint32_t pc, uint32_t interruptNum) {
        handleFault(FaultKind::usage, pc, interruptNum);
    }

    extern "C" void MemManage_Handler_C(uint32_t pc, uint32_t interruptNum) {

        handleFault(FaultKind::memManage, pc, interruptNum);
    }

    extern "C" void BusFault_Handler_C(uint32_t pc, uint32_t interruptNum) {
        handleFault(FaultKind::bus, pc, interruptNum);
    }

} // namespace Core
