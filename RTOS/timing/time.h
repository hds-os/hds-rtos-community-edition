// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

#ifndef timing_time_h
#define timing_time_h

#include <cstdint>

#include "../api/config.h"
#include "../hal/hal_constants.h"

namespace Core {

    class TaskTelemetry;

    /// @brief Whether a sleep argument is relative to now or an absolute time since boot.
    enum class SleepMode : uint8_t { relative, absolute };

    /**
     * Represents a point in absolute time or a non-negative time interval, measured in microseconds
     * since system boot. Provides arithmetic operators and user-defined literals (_us, _ms).
     */
    class Time {
    public:
        Time() : time(0) {}

        friend constexpr Time operator""_us(unsigned long long t);
        friend constexpr Time operator""_ms(unsigned long long t);
        friend constexpr Time operator""_ms(long double t);

        friend inline constexpr bool operator==(const Time& t1, const Time& t2) { return t1.time == t2.time; }
        friend inline constexpr bool operator<(const Time& t1, const Time& t2) { return t1.time < t2.time; }
        friend inline constexpr bool operator!=(const Time& t1, const Time& t2) { return !(t1 == t2); }
        friend inline constexpr bool operator<=(const Time& t1, const Time& t2) { return (t1 < t2) || (t1 == t2); }
        friend inline constexpr bool operator>(const Time& t1, const Time& t2) { return t2 < t1; }
        friend inline constexpr bool operator>=(const Time& t1, const Time& t2) { return t2 <= t1; }

        constexpr Time& operator+=(const Time t) {
            this->time += t.time;
            return *this;
        }

        constexpr Time& operator+=(const uint64_t t) { return *this += Time(t); }

        constexpr Time& operator-=(const Time t) {
            (this->time > t.time) ? this->time -= t.time : this->time = 0;
            return *this;
        }

        constexpr Time& operator-=(const uint64_t t) { return *this -= Time(t); }

        constexpr Time& operator++() {
            ++time; // +1 us
            return *this;
        }

        constexpr Time operator++(int) {
            Time old = *this;
            ++(*this);
            return old;
        }

        constexpr operator uint64_t() const { return time; }

        /// @brief Builds a Time from a microsecond value (e.g. kernel tick RTC conversion).
        static constexpr Time fromMicroseconds(uint64_t us) { return Time(us); }

    protected:
        constexpr Time(uint64_t t) : time(t) {}

    private:
        /// @brief Time value in microseconds
        uint64_t time;
    };

    inline constexpr Time operator+(const Time& t1, const Time& t2) {
        Time temp = t1;
        temp += t2;
        return temp;
    }

    inline constexpr Time operator-(const Time& t1, const Time& t2) {
        Time temp = t1;
        temp -= t2;
        return temp;
    }

    inline constexpr Time operator""_us(unsigned long long t) {
        return Time(t);
    }
    inline constexpr Time operator""_ms(unsigned long long t) {
        return Time(1000 * t);
    }
    inline constexpr Time operator""_ms(long double t) {
        return Time(static_cast<uint64_t>(1000 * t));
    }

#if !cfgUseAlarmTiming
    /// @brief Converts a microsecond duration to whole ticks (round up).
    inline constexpr uint64_t usToTicksCeil(uint64_t us) {
        return (us + HAL::MICROSECONDS_PER_TICK - 1) / HAL::MICROSECONDS_PER_TICK;
    }
#endif

    /// @brief Converts a microsecond duration to kernel time units for the active timing backend.
    /// SysTick mode: rounds up to whole ticks. Alarm mode: identity (microseconds).
    inline constexpr uint64_t usToKernelTime(uint64_t us) {
#if cfgUseAlarmTiming
        return us;
#else
        return usToTicksCeil(us);
#endif
    }

} // namespace Core

using namespace Core;

#endif
