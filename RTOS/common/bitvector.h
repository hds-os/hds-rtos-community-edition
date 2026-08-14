// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Fixed-size bit vector with word-aligned block operations for allocators and masks.

#ifndef common_bitvector_h
#define common_bitvector_h

#include <climits>
#include <cstddef>
#include <cstdint>

namespace Common {

    /**
     * A template bit vector class that supports setting, clearing, and finding bits.
     * The size of the bit vector is determined by the template parameter `size`, and the underlying storage type can be
     * specified with `word_t` (defaulting to uint32_t). The class provides methods to set and clear individual bits, as
     * well as blocks of bits, and to find the first block of unset bits of a specified size. It also includes a method
     * to find the least significant set bit.
     */
    template <size_t size, typename word_t = uint32_t> class BitVector {
    public:
        constexpr BitVector() {}

        /// @brief Get the value of the bit at position n.
        /// @param n Bit index.
        /// @return 1 if set, 0 if clear or if @a n is out of range.
        constexpr uint8_t getBit(size_t n) const {
            if (n >= size)
                return 0;
            size_t index = n / BITS_PER_ELEM;
            size_t bit = n % BITS_PER_ELEM;
            return (bitVector[index] & (1 << bit)) != 0;
        }

        /// @brief Sets bit @a n; no-op if out of range.
        /// @param n Bit index.
        /// @return `this` for chaining.
        constexpr BitVector<size, word_t>* setBit(size_t n) {
            if (n >= size)
                return this;
            size_t index = n / BITS_PER_ELEM;
            size_t bit = n % BITS_PER_ELEM;
            bitVector[index] |= (1 << bit);
            return this;
        }

        /// @brief Clears bit @a n; no-op if out of range.
        /// @param n Bit index.
        /// @return `this` for chaining.
        constexpr BitVector<size, word_t>* clearBit(size_t n) {
            if (n >= size)
                return this;
            size_t index = n / BITS_PER_ELEM;
            size_t bit = n % BITS_PER_ELEM;
            bitVector[index] &= ~((word_t)1 << bit);
            return this;
        }

        /// @brief Finds the least significant set bit in the whole vector.
        /// @param[out] outIndex Bit index on success.
        /// @return True if any bit is set.
        bool getLSB(size_t& outIndex) const {
            for (size_t wi = 0; wi < SIZE_OF_ARRAY; wi++) {
                word_t w = bitVector[wi];
                if (!w)
                    continue;
                if (findLowestBit(w, wi, 1, outIndex))
                    return true;
            }
            return false;
        }

    private:
        // Constants for bit manipulation and array sizing
        static constexpr uint8_t BITS_PER_ELEM = sizeof(word_t) * CHAR_BIT;
        static constexpr size_t SIZE_OF_ARRAY = (size + BITS_PER_ELEM - 1) / BITS_PER_ELEM;

        // The underlying storage for the bit vector, initialized to all bits cleared.
        word_t bitVector[SIZE_OF_ARRAY] = {};

        /// @brief Maps lowest set bit in word @a w at word index @a wi to a global bit index; checks @a outPos + @a n.
        bool findLowestBit(word_t w, size_t wi, size_t n, size_t& outPos) const {
#if (defined(__ICCARM__) || defined(__IAR_SYSTEMS_ICC__)) && defined(__CLZ)
            word_t lowestBit = w & -w;
            const unsigned tz = 31 - __CLZ(lowestBit);
            outPos = wi * BITS_PER_ELEM + tz;
            return outPos + n <= size;
#elif defined(__ICCARM__) || defined(__IAR_SYSTEMS_ICC__)
            for (size_t bit = 0; bit < BITS_PER_ELEM; bit += n) {
                if (w & (word_t(1) << bit)) {
                    outPos = wi * BITS_PER_ELEM + bit;
                    return outPos + n <= size;
                }
            }
            return false;
#elif defined(__GNUC__) || defined(__clang__)
            const unsigned tz = (sizeof(word_t) == sizeof(unsigned)) ? __builtin_ctz((unsigned)w)
                                                                     : __builtin_ctzll((unsigned long long)w);
            outPos = wi * BITS_PER_ELEM + tz;
            return outPos + n <= size;
#else
            for (size_t bit = 0; bit < BITS_PER_ELEM; bit += n) {
                if (w & (word_t(1) << bit)) {
                    outPos = wi * BITS_PER_ELEM + bit;
                    return outPos + n <= size;
                }
            }
            return false;
#endif
        }
    };

} // namespace Common

#endif
