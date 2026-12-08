// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Argument structs for SVC handlers: the active SVC number selects which struct the @c void* points to.

#ifndef core_param_struct_h
#define core_param_struct_h

#include <cstdint>
using std::uint8_t;

#include "../common/statuses.h"

#include "../hal/hal_types.h"
using HAL::IRQPriority;
using HAL::IVTEntry;

#include "../sync/event.h"

#include "../timing/time.h"

namespace IPC {
    class SharedSemaphore;
}

namespace Core {

    /// @brief Function type invoked via @c SVC::callPriviliged.
    using pPrivilegedCall = Common::Status (*)(void*);

    class SporadicTask;
    class Semaphore;

    /**
     * Structures for passing parameters to SVC handlers. These are used as a unilateral convention for passing
     * parameters to SVC handlers, and the actual SVC number is used to determine which structure to cast the argument
     * to. This way we can avoid issues with variadic arguments and ensure type safety.
     */

    /// @brief Parameters for @c SVC::changePri.
    struct SVCChangePri {
        Task* task;           ///< Task whose priority is changed.
        uint8_t newPriority; ///< New priority value.
    };

    /// @brief Parameters for @c SVC::registerInterrupt.
    struct SVCRegisterInterrupt {
        IVTEntry entry;       ///< IRQ vector slot to bind.
        IRQPriority priority; ///< NVIC priority for the IRQ.
        void (*isr)();        ///< ISR function registered in the vector table.
    };

    /// @brief Parameters for @c SVC::callPriviliged.
    struct SVCCallPriviliged {
        pPrivilegedCall function; ///< Privileged routine to run.
        void* args;               ///< Opaque argument for @a function.
    };

    /// @brief Parameters for @c SVC::signal (semaphore).
    struct SVCSignalSem {
        Semaphore* sem; ///< Target semaphore.
        int n;          ///< Increment amount.
    };

    /// @brief Parameters for @c SVC::sleep.
    struct SVCSleep {
        Time time;           ///< Duration or absolute instant (microseconds since boot).
        SleepMode mode;      ///< Relative to now or absolute.
    };

    /// @brief Parameters for @c SVC::waitForEvent.
    struct SVCWaitForEvent {
        SporadicTask* task;       ///< Sporadic task that must be the running task.
        eventmask_t mask;         ///< Mask for this wait only.
        Event::MaskingMode mode;  ///< AND/OR for this wait only.
    };

    /// @brief Parameters for @c SVC::signalSporadic.
    struct SVCSignalSporadic {
        SporadicTask* task; ///< Sporadic task to signal.
        eventmask_t mask;   ///< Event bits to set.
    };

} // namespace Core

#endif
