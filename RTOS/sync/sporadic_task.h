// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef sync_sporadic_task_h
#define sync_sporadic_task_h

#include "../core/task.h"

#include "../common/statuses.h"
using Common::Status;

#include "event.h"

#include "../api/config.h"

namespace Core {

    class SporadicTask;

    typedef SingleLinkedListElem<SporadicTask*> Signalable;

    /**
     * Configuration parameters for a sporadic task, specifying the event mask
     * and masking mode that determine when the task is activated.
     */
    struct SporadicParams {
        eventmask_t mask;
        Event::MaskingMode mode;

        constexpr SporadicParams() : mask(1), mode(Event::MaskingMode::Or) {}
    };

    /**
     * Represents a sporadic task triggered by an event consisting of one or more asynchronous signals.
     * The task blocks until the configured signal mask condition is met.
     */
    class SporadicTask : public Task {
    public:
        /// @brief System call handler for signaling a sporadic task's event.
        static Status signal(void*);

        /// @brief Signals this task's event from an ISR context.
        /// @param signals The signals to send
        void signalFromISR(eventmask_t signals = 1) { myEvent.signalFromISR(signals); }

        /// @brief System call handler for blocking until this task's event is complete.
        static Status waitForMyEvent(void*);

        /// @brief System call handler for blocking mid-activation on a mask and mode.
        static Status waitForEvent(void*);

        /// @brief Sets the pending signal mask for deferred processing.
        /// @param signal The signal mask to set as pending
        void setPendingSignal(eventmask_t signal) { pendingSignals = signal; }

        /// @brief Gets the current pending signal mask.
        constexpr eventmask_t getPendingSignals() const { return pendingSignals; }

    protected:
        /// @brief Constructs a sporadic task with the given parameters and task configuration.
        /// @param sp The sporadic task parameters (mask and mode)
        /// @param cfg The task configuration
        SporadicTask(const SporadicParams* sp, const TaskConfig& cfg = TaskConfig{})
            : Task(cfg), myEvent(this, sp->mask, sp->mode)
        {
        }

        virtual void run() = 0;

    private:
        /// @brief The event this sporadic task waits on
        Event myEvent;
        /// @brief Signals pending for deferred processing
        eventmask_t pendingSignals{};

    };

} // namespace Core

#endif
