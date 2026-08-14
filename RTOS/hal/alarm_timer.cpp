// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "alarm_timer.h"

#include "../api/config.h"
#include "../core/cpu_local.h"
#include "hal_proc.h"
#include "kernel_timer.h"

#if cfgUseAlarmTiming

extern "C" {
    #include "device.h"
}

    #if cfgUseIVTRelocation
        #ifndef RTOS_ALARM_TIM_IRQn
            #error                                                                                                     \
                "RTOS_ALARM_TIM_IRQn must be defined in rtos_device_config.h when cfgUseAlarmTiming=1 and cfgUseIVTRelocation=1"
        #endif
    #endif

namespace HAL {
    namespace AlarmTimer {
        namespace {
            volatile uint32_t highWord = 0;
        } // namespace

        void init() {
            KernelTimer::ensureRunning();

            highWord = 0;
            RTOS_KERNEL_TIM->DIER &= ~TIM_DIER_CC1IE;
            RTOS_KERNEL_TIM->SR &= ~TIM_SR_CC1IF;
            RTOS_KERNEL_TIM->SR &= ~TIM_SR_UIF;
            RTOS_KERNEL_TIM->DIER |= TIM_DIER_UIE;
        }

        void arm(uint32_t delta) {
            const uint32_t cnt = RTOS_KERNEL_TIM->CNT;
            const uint32_t target = cnt + delta;

            RTOS_KERNEL_TIM->CCR1 = target;
            RTOS_KERNEL_TIM->SR &= ~TIM_SR_CC1IF;
            RTOS_KERNEL_TIM->DIER |= TIM_DIER_CC1IE;

            // Guard against the target already being in the past due to
            // time elapsed between reading CNT and writing CCR1.
            const uint32_t elapsed = RTOS_KERNEL_TIM->CNT - cnt;
            if (elapsed < delta) {
                return;
            }

            RTOS_KERNEL_TIM->SR &= ~TIM_SR_CC1IF;
            RTOS_KERNEL_TIM->DIER &= ~TIM_DIER_CC1IE;
            Core::CPULocal::timingPending = true;
            HAL::setYieldPending();
        }

        void disarm() {
            RTOS_KERNEL_TIM->DIER &= ~TIM_DIER_CC1IE;
            RTOS_KERNEL_TIM->SR &= ~TIM_SR_CC1IF;
        }

        uint32_t now() {
            return RTOS_KERNEL_TIM->CNT;
        }

        uint64_t now64() {
            uint32_t hi1;
            uint32_t cnt;
            uint32_t hi2;
            do {
                hi1 = highWord;
                cnt = RTOS_KERNEL_TIM->CNT;
                hi2 = highWord;
            } while (hi1 != hi2);
            return (static_cast<uint64_t>(hi1) << 32) | static_cast<uint64_t>(cnt);
        }

        void handleOverflow() {
            RTOS_KERNEL_TIM->SR &= ~TIM_SR_UIF;
            ++highWord;
        }

        void handleIRQ() {
            RTOS_KERNEL_TIM->SR &= ~TIM_SR_CC1IF;
            RTOS_KERNEL_TIM->DIER &= ~TIM_DIER_CC1IE;
            Core::CPULocal::timingPending = true;
            HAL::setYieldPending();
        }
    } // namespace AlarmTimer
} // namespace HAL

extern "C" void RTOS_AlarmTimer_IRQHandler(void) {
    if (RTOS_KERNEL_TIM->SR & TIM_SR_UIF) {
        HAL::AlarmTimer::handleOverflow();
    }
    if (RTOS_KERNEL_TIM->SR & TIM_SR_CC1IF) {
        HAL::AlarmTimer::handleIRQ();
    }
}

#endif // cfgUseAlarmTiming
