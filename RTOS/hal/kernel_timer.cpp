// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "kernel_timer.h"

#include "../api/config.h"

#if KERNEL_TIM_PERIPHERAL_USED

extern "C" {
    #include "device.h"
}

    #ifndef RTOS_KERNEL_TIM
        #error                                                                                                         \
            "RTOS_KERNEL_TIM must be defined in rtos_device_config.h when cfgUseAlarmTiming=1 or cfgUseTelemetryTimer=1"
    #endif
    #ifndef RTOS_KERNEL_TIM_RCC_ENR
        #error                                                                                                         \
            "RTOS_KERNEL_TIM_RCC_ENR must be defined in rtos_device_config.h when cfgUseAlarmTiming=1 or cfgUseTelemetryTimer=1"
    #endif
    #ifndef RTOS_KERNEL_TIM_RCC_EN_BIT
        #error                                                                                                         \
            "RTOS_KERNEL_TIM_RCC_EN_BIT must be defined in rtos_device_config.h when cfgUseAlarmTiming=1 or cfgUseTelemetryTimer=1"
    #endif
    #ifndef RTOS_KERNEL_TIM_CLOCK_HZ
        #error                                                                                                         \
            "RTOS_KERNEL_TIM_CLOCK_HZ must be defined in rtos_device_config.h when cfgUseAlarmTiming=1 or cfgUseTelemetryTimer=1"
    #endif

namespace HAL {
    namespace KernelTimer {
        namespace {
            static constexpr uint32_t kPrescaler = (RTOS_KERNEL_TIM_CLOCK_HZ / 1000000U) - 1U;
            static_assert(RTOS_KERNEL_TIM_CLOCK_HZ >= 1000000U && (RTOS_KERNEL_TIM_CLOCK_HZ % 1000000U) == 0U,
                          "RTOS_KERNEL_TIM_CLOCK_HZ must be an integer multiple of 1 MHz");
        } // namespace

        void ensureRunning() {
            if (RTOS_KERNEL_TIM->CR1 & TIM_CR1_CEN)
                return;

            RTOS_KERNEL_TIM_RCC_ENR |= RTOS_KERNEL_TIM_RCC_EN_BIT;

            RTOS_KERNEL_TIM->CR1 = 0;
            RTOS_KERNEL_TIM->DIER = 0;
            RTOS_KERNEL_TIM->SR = 0;
            RTOS_KERNEL_TIM->CNT = 0;
            RTOS_KERNEL_TIM->PSC = static_cast<uint16_t>(kPrescaler);
            RTOS_KERNEL_TIM->ARR = 0xFFFFFFFFU;
            RTOS_KERNEL_TIM->EGR = TIM_EGR_UG;
            RTOS_KERNEL_TIM->CR1 = TIM_CR1_CEN;
        }

        uint32_t rawCnt() {
            return RTOS_KERNEL_TIM->CNT;
        }
    } // namespace KernelTimer
} // namespace HAL

#endif // KERNEL_TIM_PERIPHERAL_USED
