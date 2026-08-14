// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c InitializerTask singleton and startup @c run() sequence.

#include "init.h"
#include "cpu_local.h"

#include "../hal/hal_init.h"
#include "../hal/hal_proc.h"
#include "../hal/hal_handlers.h"

#include "../common/svc.h"
#include "../core/param_struct.h"
using Core::SVCChangePri;

#include "../api_imp/kernel.h"
using Kernel::KernelUtils;

#include "../mpu/mpu_sections.h"

extern void userMain(void);

namespace Core {

    InitializerTask* InitializerTask::getInstance() {
        static KERNEL_DATA_SECTION InitializerTask inst;
        return &inst;
    }

    Status InitializerTask::changePri(uint8_t newPriority) {
        SVCChangePri params{.task = this, .newPriority = newPriority};
        HAL::systemCall(toSVCNum(SVC::changePri), &params);
        return KernelUtils::getSVCStatusOfRunning();
    }

    void InitializerTask::run() {
        HAL::init();

        CPULocal::setReady();

        userMain();

        HAL::setPrivUnprivMode(1);

        this->changePri(LOWEST_PRIO);

        while (true) {
            HAL::hibernate();
        }
    }

} // namespace Core
