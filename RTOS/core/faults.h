// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Fault taxonomy, @c FaultInfo snapshot, @c FaultHandlerTask, and C fault stubs.

#ifndef core_faults_h
#define core_faults_h

#include <cstdint>
using std::uint32_t;

#include "task.h"
#include "stack.h"
#include "stack.inl"

namespace Core {
    class Task;
}

namespace Core {

    /**
     * FaultKind enumerates the different types of faults that can occur in the system.
     */
    enum class FaultKind : uint8_t {
        hard = 1,
        memManage = 2,
        bus = 3,
        usage = 4,
    };

    /**
     * FaultContext enumerates the different contexts in which a fault can occur
     */
    enum class FaultContext : uint8_t {
        kernel = 1,    ///< SVC / PendSV / SysTick / other kernel exceptions.
        interrupt = 2, ///< Device interrupt context.
        task = 3,      ///< Thread mode (user task).
    };

    /**
     * FaultInfo stores information about a fault that can be used by the kernel and optionally by the user to handle
     * faults.
     */
    struct FaultInfo {
        FaultKind kind;
        FaultContext context;
        uint32_t pc;              ///< Program counter at fault.
        uint32_t interruptNum; ///< Exception number; non-zero in IRQ/fault frames.
        Task* task;            ///< Running task when @a interruptNum indicates thread mode.
    };

    /**
     * FaultHandlerTask is a special task that is used to handle faults that occur in thread mode (user tasks). When a
     * fault occurs in thread mode, the kernel will switch to this task to handle the fault. The user can provide a
     * custom handler by defining usetTaskFaultHandler function.
     */
    class FaultHandlerTask final : public Task {
    public:
        /// @return Singleton fault-handler task.
        static FaultHandlerTask* getInstance();

        /// @brief Invokes the weak user hook or kills the faulted task, then exits.
        virtual void run() override;

        /// @brief Stack region used while running the fault handler body.
        void setFaultHandlerStack(Stack* stack) { this->faultHandlerStack = stack; }

    private:
        FaultHandlerTask() : Task(makeTaskCfg(HIGHEST_PRIO)) {}

        virtual Stack* getUserStack() const override { return faultHandlerStack; }

        virtual bool checkPriority(uint8_t pri) override { return (pri >= HIGHEST_PRIO && pri <= LOWEST_PRIO); }

        Stack* faultHandlerStack = nullptr;
    };

    /// @brief C entry from naked fault stubs (populate @c FaultInfo then @c handleFault path).
    /// @param pc Faulting PC.
    /// @param interruptNum ARM exception number.
    extern "C" void HardFault_Handler_C(uint32_t pc, uint32_t interruptNum);
    extern "C" void UsageFault_Handler_C(uint32_t pc, uint32_t interruptNum);
    extern "C" void MemManage_Handler_C(uint32_t pc, uint32_t interruptNum);
    extern "C" void BusFault_Handler_C(uint32_t pc, uint32_t interruptNum);

    /// @brief True for low-numbered exceptions used as kernel infrastructure (not thread/device IRQ).
    /// @param interruptNum Raw exception number from the CPU.
    inline bool isKernelExceptionContext(uint32_t interruptNum) {
        // return interruptNum == 11u || interruptNum == 14u || interruptNum == 15u;
        return interruptNum <= 15u &&
               interruptNum !=
                   0u; // Any exception with exception number <= 15 (excluding thread mode) is a kernel exception
    }

} // namespace Core

#endif
