// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#include "telemetry.h"

#if cfgUseTelemetry

namespace Core {

    // Helper function to recalculate mean and m2 for both response and exec time
    bool meanM2Helper(Time& mean, uint64_t& m2, Time newTime, uint64_t n, bool shouldCalcM2) {
        Time delta, delta2;
        // Response time mean and m2
        if (newTime >= mean) {
            delta = newTime - mean;
            mean += delta / n;
        } else {
            delta = mean - newTime;
            mean -= delta / n;
        }

        if (!shouldCalcM2)
            return true;

        delta2 = newTime - mean;

        uint64_t prod =
            delta * delta2; // Overflow here can happen only if delta is bigger than 71.5 minutes? VERY UNEXPECTED
        uint64_t new_m2 = m2 + prod; // Overflow here can happen by accumulating over time
        if (new_m2 < m2) {
            return false; // Overflow
        } else {
            m2 = new_m2;
        }
        return true;
    }

    void telemetryUpdateEndActivation(TaskTelemetry* t, Time endTime) {
        if (!t)
            return;

        if (t->startResponseTime == Time(0_us))
            return; // End activation called without calling start activation before

        if (t->activationsCount > WEIGHT_FACTOR && t->activationsCount > WEIGHT_FACTOR * t->meanResponseTime)
            return; // Practically impossible to change mean value anymore (integer divison with big number)

        Time responseTime = endTime - t->startResponseTime;
        Time lastExecTime = endTime - t->startExecTime;
        t->execTime += lastExecTime; // Total execution time in last activation

        if (t->activationsCount == 0) { // First activation
            t->activationsCount = 1;

            t->meanResponseTime = responseTime;
            t->minResponseTime = responseTime;
            t->maxResponseTime = responseTime;
            t->M2response = 0;

            t->meanExecTime = t->execTime;
            t->minExecTime = t->execTime;
            t->maxExecTime = t->execTime;
            t->M2exec = 0;

            return;
        }

        if (responseTime < t->minResponseTime)
            t->minResponseTime = responseTime;
        else if (responseTime > t->maxResponseTime)
            t->maxResponseTime = responseTime;
        if (t->execTime < t->minExecTime)
            t->minExecTime = t->execTime;
        else if (t->execTime > t->maxExecTime)
            t->maxExecTime = t->execTime;

        t->activationsCount++;

        // Response time mean and m2
        if (!meanM2Helper(t->meanResponseTime, t->M2response, responseTime, t->activationsCount, !t->m2Overflow))
            t->m2Overflow = true;
        // Execution time mean and m2
        if (!meanM2Helper(t->meanExecTime, t->M2exec, t->execTime, t->activationsCount, !t->m2Overflow))
            t->m2Overflow = true;
    }

    void telemetryStartActivation(TaskTelemetry* t, Time startTime) {
        if (!t)
            return;

        t->startResponseTime = startTime;
        t->startExecTime = startTime;
        t->execTime = Time(0_us);
    }

    void telemetryStartExecution(TaskTelemetry* t, Time startTime) {
        if (!t)
            return;

        t->startExecTime = startTime;
    }

    void telemetryEndExecution(TaskTelemetry* t, Time endTime) {
        if (!t)
            return;

        if (t->startExecTime == Time(0_us))
            return; // End execution called without start execution before it
        t->execTime += (endTime - t->startExecTime);
    }

    void telemetryDeadlineMiss(TaskTelemetry* t) {
        if (!t)
            return;

        t->deadlineMisses++;
    }

} // namespace Core

#endif
