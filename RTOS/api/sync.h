// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef api_sync_h
#define api_sync_h

#include "../sync/sync.h"

#include "../common/statuses.h"
using Common::Status;

namespace Kernel {

    /// @brief Dijkstra counting semaphore for same-core task synchronization.
    class Semaphore : private Core::Semaphore {
    public:
        /// @brief Creates a semaphore with the given initial count (default 1).
        /// @param initVal Initial semaphore value.
        Semaphore(unsigned initVal = 1) : Core::Semaphore(initVal) {}

        /// @brief Decrements the count; blocks while count is zero.
        /// @return Status of the operation.
        Status wait();

        /// @brief Increments the count by the given amount (default 1), possibly unblocking waiters.
        /// @param n Amount to add to the count.
        /// @return Status of the operation.
        Status signal(int n = 1);
    };

    /// @brief Mutex for mutual exclusion between tasks on the same core.
    class Mutex : private Core::Mutex {
    public:
        /// @brief Acquires the mutex; blocks if already held.
        /// @return Status of the operation.
        Status acquire();

        /// @brief Releases the mutex.
        /// @return Status of the operation.
        Status release();
    };

} // namespace Kernel

#include "sync.inl"

#endif
