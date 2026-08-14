// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef core_task_prio_h
#define core_task_prio_h

#include "../api/config.h"

#include <cstdint>
using std::uint8_t;

namespace Core {

    static_assert(cfgUserPriorityLevels >= 16 && cfgUserPriorityLevels <= 254,
                  "cfgUserPriorityLevels must be in range 16..254.");

    /// @brief Highest numeric priority usable for normal user tasks (0 reserved for kernel init task).
    constexpr uint8_t HIGHEST_USER_PRIO = 1;
    /// @brief Lowest numeric priority for normal user tasks (derived from @c cfgUserPriorityLevels).
    constexpr uint8_t LOWEST_USER_PRIO = static_cast<uint8_t>(HIGHEST_USER_PRIO + cfgUserPriorityLevels - 1);
    /// @brief Just above highest user (kernel initializer band).
    constexpr uint8_t HIGHEST_PRIO = HIGHEST_USER_PRIO - 1;
    /// @brief Just below lowest user (idle band).
    constexpr uint8_t LOWEST_PRIO = LOWEST_USER_PRIO + 1;

    /// @brief Default @c TaskConfig::priority if the user does not override it.
    constexpr uint8_t DEFAULT_USER_TASK_PRIO_VALUE =
        static_cast<uint8_t>(HIGHEST_USER_PRIO + (cfgUserPriorityLevels - 1) / 2);

    /**
     * Structure that defines Task priority. (contains only a 8bit value)
     * Relational operators are defined -> lowest number is highest priority.
     */
    struct TaskPriority {
        uint8_t value; ///< Raw priority value.

        /// @brief Constructs a priority, defaulting to the idle band.
        /// @param v Priority value (clamped by @c sanitizePriority when building configs).
        constexpr explicit TaskPriority(uint8_t v = LOWEST_PRIO) : value(v) {}

        TaskPriority(const TaskPriority&) = default;
        TaskPriority& operator=(const TaskPriority&) = default;

        /// @brief Copy from volatile (read from cross-core shared memory).
        TaskPriority(const volatile TaskPriority& other) : value(other.value) {}
        /// @brief Assign to volatile (write to cross-core shared memory).
        void operator=(const TaskPriority& other) volatile { value = other.value; }

        friend inline constexpr bool operator==(const TaskPriority& t1, const TaskPriority& t2) {
            return t1.value == t2.value;
        }
        friend inline constexpr bool operator<(const TaskPriority& t1, const TaskPriority& t2) {
            return t1.value > t2.value;
        }
        friend inline constexpr bool operator!=(const TaskPriority& t1, const TaskPriority& t2) { return !(t1 == t2); }
        friend inline constexpr bool operator<=(const TaskPriority& t1, const TaskPriority& t2) {
            return (t1 < t2) || (t1 == t2);
        }
        friend inline constexpr bool operator>(const TaskPriority& t1, const TaskPriority& t2) { return t2 < t1; }
        friend inline constexpr bool operator>=(const TaskPriority& t1, const TaskPriority& t2) { return t2 <= t1; }
    };

    /// @brief Clamps a user-supplied priority into @c HIGHEST_USER_PRIO .. @c LOWEST_USER_PRIO.
    /// @param p Requested priority.
    /// @return Sanitized value safe to store in @c TaskConfig.
    inline constexpr uint8_t sanitizePriority(uint8_t p) {
        if (p < HIGHEST_USER_PRIO)
            return HIGHEST_USER_PRIO;
        if (p > LOWEST_USER_PRIO)
            return LOWEST_USER_PRIO;
        return p;
    }
} // namespace Core

#endif
