// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef kernel_runnable_h
#define kernel_runnable_h

namespace Kernel {

    /// @brief Interface for code invoked when a task is activated.
    class Runnable {

    public:
        /// @brief Called by the task implementation when the task runs its activation step.
        virtual void activate() = 0;
    };

} // namespace Kernel

#endif
