// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief @c InitializerTask — privileged bootstrap then idle at lowest priority.

#ifndef core_init_h
#define core_init_h

#include "task.h"
#include "stack.h"
#include "stack.inl"

namespace Core {

    /**
     * The InitializerTask is a special task that runs at kernel startup in privilged mode.
     * It is responsible for initializing the system and starting user tasks.
     * After initialization, it lowers its priority to become the idle task, which runs when no
     * other tasks are ready.
     */
    class InitializerTask final : public Task {
    public:
        /// @return Singleton initializer / idle task control block.
        static InitializerTask* getInstance();

        /// @brief Performs one-time init, calls @c userMain, switches to unprivileged mode, then idles in @c hibernate().
        virtual void run() override;

        /// @brief Supplies the user stack used before the first context switch.
        void setInitializerStack(Stack* stack) { this->initializerStack = stack; }

    private:
        /// @brief Builds the bootstrap task at @c HIGHEST_PRIO before switching to user main and idle.
        InitializerTask() : Task(makeTaskCfg(HIGHEST_PRIO)) {}

        /// @brief Changes this task's priority (used when dropping to idle priority after init).
        Status changePri(uint8_t newPriority);

        /// @return User stack region until the first context switch (@c setInitializerStack).
        virtual Stack* getUserStack() const override { return initializerStack; }

        /// @brief Allows full kernel priority range @c HIGHEST_PRIO .. @c LOWEST_PRIO for the initializer/idle task.
        virtual bool checkPriority(uint8_t pri) override { return (pri >= HIGHEST_PRIO && pri <= LOWEST_PRIO); }

        /// @brief Stack used while privileged bootstrap runs; becomes idle stack after priority drop.
        Stack* initializerStack = nullptr;
    };

} // namespace Core

#endif
