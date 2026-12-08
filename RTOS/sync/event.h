// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef sync_event_h
#define sync_event_h

#include <cstdint>
using std::uint8_t;

namespace Core {

    typedef uint8_t eventmask_t;

    class SporadicTask;

    /**
     * Class representing an event used to synchronize sporadic tasks. Events accumulate signals
     * and wake the owner task when the configured mask condition (Or/And) is met.
     */
    class Event {
    public:
        /// @brief Masking mode for event completion: Or requires any signal, And requires all signals.
        enum class MaskingMode { Or, And };

        /// @brief Constructs an Event bound to a sporadic task with a given signal mask and mode.
        /// @param owner The sporadic task that owns this event
        /// @param mask The signal mask that defines event completion
        /// @param mode The masking mode (Or or And)
        constexpr Event(SporadicTask* owner, eventmask_t mask = 1, MaskingMode mode = MaskingMode::Or)
            : myOwner(owner), myMask(mask), myMode(mode) {}

        /// @brief Blocks the owner task until the specified signals satisfy the mask condition.
        /// @param signals The signal mask to wait for
        void wait(eventmask_t signals);

        /// @brief Blocks the owner task until the default mask condition is met.
        void wait() { wait(myMask); }

        /// @brief Blocks mid-activation until @a signals satisfy @a mode; does not start a new activation.
        void waitResume(eventmask_t signals, MaskingMode mode);

        /// @brief Sends signals to this event, potentially waking the owner task.
        /// @param signals The signals to send
        void signal(eventmask_t signals = 1);

        /// @brief Sends signals to this event from an ISR context.
        /// @param signals The signals to send
        void signalFromISR(eventmask_t signals = 1);

    private:
        enum class WaitKind : uint8_t { none, activation, resume };

        /// @brief Checks whether the accumulated signals satisfy the mask condition.
        bool isComplete(eventmask_t signals, MaskingMode mode) const {
            return ((mode == MaskingMode::And) && ((mySignals & signals) == signals) ||
                    (mode == MaskingMode::Or) && (mySignals & signals));
        }

        void waitInternal(eventmask_t signals, MaskingMode mode, WaitKind kind);
        void wakeOwner(eventmask_t signalsJustSent, bool fromIsr);

        /// @brief The sporadic task that owns this event
        SporadicTask* myOwner = nullptr;
        /// @brief The mask to be reached by the signals
        const eventmask_t myMask = 1;
        /// @brief The masking mode (Or or And)
        MaskingMode myMode = MaskingMode::Or;
        /// @brief The accumulated signals
        eventmask_t mySignals = 0;
        /// @brief The signals being waited for
        eventmask_t myWaitingSignals = 0;
        /// @brief AND/OR mode for the wait in progress
        MaskingMode myWaitingMode = MaskingMode::Or;
        /// @brief Whether the owner task is currently waiting on this event
        bool isWaiting = false;
        /// @brief Activation boundary wait vs mid-activation resume wait
        WaitKind waitKind = WaitKind::none;
    };

} // namespace Core

#endif
