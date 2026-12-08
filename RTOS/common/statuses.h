// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Status codes returned from kernel system calls and related operations.

#ifndef common_statuses_h
#define common_statuses_h

namespace Common {

    /// @brief Result of an SVC or kernel operation (success or error reason).
    enum class Status : unsigned int {
        ok, ///< Success.

        illegalSVC, ///< Invalid or unsupported SVC number.

        nullParam,  ///< Null pointer where a valid pointer was required.
        outOfRange, ///< Numeric or index argument out of allowed range.

        periodicTasksOnly, ///< Operation valid only for periodic tasks.

        ownerOnly, ///< Operation valid only for the current mutex owner.

        notCurrentTask, ///< Operation valid only when the running task is the target sporadic task.

        alreadyRegistered,     ///< Interrupt template already registered for that slot.
        noDynamicRegistration, ///< Interrupt template does not support dynamic registration.
    };
} // namespace Common

#endif
