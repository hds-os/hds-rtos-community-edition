// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief SVC vector storage, @c SVC_Handler_C, @c switchContext, @c processPendingISRs, and @c callPriviliged.

#include "handlers.h"

#include "cpu_local.h"
#include "../hal/hal_constants.h"
#include "../mpu/mpu_sections.h"

#include "../timing/telemetry.h"
#include "../timing/time.h"
#include "../hal/telemetry_timer.h"

namespace Core {

    KERNEL_DATA_SECTION pSVCHandler Handlers::hvt[toSVCNum(Common::SVC::limit)] = {};

    /// @brief Validates @a svcNum, runs @c entry, dispatches the handler, stores status on the caller task, @c exit().
    /// @note No stack-local variables may be used after @c entry()—the stack pointer may change.
    extern "C" void SVC_Handler_C(svcnum_t svcNum, void* arg) {
        bool b = checkSVCNum(svcNum);
        if (!b) {
            CPULocal::getRunning()->setSVCStatus(Status::illegalSVC);
            return;
        }

        entry(svcNum, arg);
        // Warning: local auto variables must NOT be used
        // from this point onwards, becasue tha stack has possibly been changed.
        static Task* callerTask = CPULocal::getRunning();
        callerTask->setSVCStatus(Core::Handlers::call(CPULocal::getSVCNum(), CPULocal::getSVCArg()));

        exit();
    }

    // Handler for SVC call that allows calling a privileged function from user tasks. The argument is a pointer to
    // SVCCallPriviliged struct that contains the function pointer and its argument.
    Status callPriviliged(void* arg) {
        auto* params = reinterpret_cast<SVCCallPriviliged*>(arg);
        if (params == nullptr || params->function == nullptr) {
            return Status::nullParam;
        }

        return params->function(params->args);
    }

    /// @brief PendSV helper: saves old PSP, optional telemetry/timeslice/MPU, commits @c nextRunning as @c running,
    /// returns new PSP.
    /// @param sp PSP value supplied by the exception frame.
    /// @return Pointer to the saved PSP slot of the new running task.
    extern "C" void* switchContext(stkptr_t sp) {
        // Old running saves its current psp so it can later restore
        *(Core::CPULocal::getRunning()->getSavedSP()) = sp;

#if cfgUseTelemetry
        if (auto t = CPULocal::getRunning()->getTelemetry()) {
            telemetryEndExecution(t, telemetryNow());
        }
        if (auto t = CPULocal::getNextRunning()->getTelemetry()) {
            telemetryStartExecution(t, telemetryNow());
        }
#endif
#if cfgUseTimesharing
        Task* next = CPULocal::getNextRunning();
        if (next->isCooperative()) {
            const uint64_t sliceEnd = CPULocal::getTiming()->getNow() + usToKernelTime(cfgTimeSlice);
            CPULocal::setExpiration(sliceEnd);
    #if cfgUseAlarmTiming
            CPULocal::getTiming()->armNextIfEarlier(sliceEnd);
    #else
            CPULocal::timesliceTicksRemaining = static_cast<uint32_t>(usToKernelTime(cfgTimeSlice));
    #endif
        }
#endif

        // Sets new running
        Core::CPULocal::setRunning(Core::CPULocal::getNextRunning());

        // Returns saved psp of new running so pendsv can restore context
        return Core::CPULocal::getNextRunning()->getSavedSP();
    }

    /// @brief SysTick/PendSV path: timing, IRQ sporadic signals, IPC controllers; nonzero if PendSV must switch
    /// context.
    /// @return 1 if @c running and @c nextRunning differ, else 0.
    extern "C" uint32_t processPendingISRs() {
        if (Core::CPULocal::timingPending) {
            Core::CPULocal::timingPending = false;
            Core::CPULocal::getTiming()->handle();
        }

        if (Core::CPULocal::interruptPending) {
            Core::CPULocal::interruptPending = false;
            Core::CPULocal::getInterruptControl()->handle();
        }

        if (Core::CPULocal::getRunning() != Core::CPULocal::getNextRunning()) {
            return 1; // PendSV should do the context switching
        }

        return 0; // PendSV skips context swithcing as the current running task remains the highest priority
    }
} // namespace Core
