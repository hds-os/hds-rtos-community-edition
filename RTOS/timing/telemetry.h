// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef timing_telemetry_h
#define timing_telemetry_h

#include "../api/config.h"

#if cfgUseTelemetry

    #include "time.h"

namespace Core {

    /// @brief When activations/mean exceeds this factor, telemetry updates are stopped to avoid drift.
    const uint64_t WEIGHT_FACTOR = 10000;

    /**
     * Holds telemetry data for a task's execution and response times, including min/max/mean values
     * and running sums for variance calculation using Welford's algorithm.
     */
    struct TaskTelemetry {
        /// @brief If overflow happened, stop calculating M2 values
        bool m2Overflow;

        /// @brief Total number of task activations
        uint64_t activationsCount;
        /// @brief Number of deadline misses
        uint64_t deadlineMisses;

        /// @brief Timestamp when the task became ready for its current activation
        Time startResponseTime;
        /// @brief Timestamp when the task started executing on the CPU
        Time startExecTime;
        /// @brief Accumulated CPU execution time for the current activation
        Time execTime;

        /// @brief Minimum response time across all activations
        Time minResponseTime;
        /// @brief Maximum response time across all activations
        Time maxResponseTime;
        /// @brief Minimum execution time across all activations
        Time minExecTime;
        /// @brief Maximum execution time across all activations
        Time maxExecTime;

        /// @brief Running mean of response times
        Time meanResponseTime;
        /// @brief Running sum of squared differences for response time variance
        uint64_t M2response;
        /// @brief Running mean of execution times
        Time meanExecTime;
        /// @brief Running sum of squared differences for execution time variance
        uint64_t M2exec;

        TaskTelemetry()
            : m2Overflow(false), activationsCount(0), deadlineMisses(0), startResponseTime(0_us), startExecTime(0_us),
              execTime(0_us), minResponseTime(0_us), maxResponseTime(0_us), minExecTime(0_us), maxExecTime(0_us),
              meanResponseTime(0_us), M2response(0), meanExecTime(0_us), M2exec(0) {}
    };

    /// @brief Updates telemetry statistics at the end of a task activation.
    /// @param telemetry The telemetry structure to update
    /// @param now The current time
    void telemetryUpdateEndActivation(TaskTelemetry*, Time);

    /// @brief Records the start of a new task activation.
    /// @param telemetry The telemetry structure to update
    /// @param now The current time
    void telemetryStartActivation(TaskTelemetry*, Time);

    /// @brief Records the start of task execution on the CPU.
    /// @param telemetry The telemetry structure to update
    /// @param now The current time
    void telemetryStartExecution(TaskTelemetry*, Time);

    /// @brief Records the end of task execution on the CPU (e.g. preemption or completion).
    /// @param telemetry The telemetry structure to update
    /// @param now The current time
    void telemetryEndExecution(TaskTelemetry*, Time);

    /// @brief Increments the deadline miss counter for the given task.
    /// @param telemetry The telemetry structure to update
    void telemetryDeadlineMiss(TaskTelemetry*);

} // namespace Core
#endif

#endif
