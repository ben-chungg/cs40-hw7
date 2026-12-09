/*
 * bitpack.c
 * Authors: Charles Rowe and Benjamin Chung
 * Date: 10/27/2026
 * Assignment: arith
 *
 * Implementation of the Bitpack interface (bitpack.h): tests whether a value
 * fits in a given number of bits (Bitpack_fitsu, Bitpack_fitss), extracts a
 * field from a MAX_WIDTH-bit word (Bitpack_getu, Bitpack_gets), and returns a
 * copy of a word with one field replaced (Bitpack_newu, Bitpack_news).
 *
 * A field is its width in bits (0 to MAX_WIDTH) and index of least significant
 * bit (lsb). width + lsb must not exceed MAX_WIDTH. Words are passed/returned
 * by value, so word is never modified in place. Arguments out of range fail a
 * (Hanson) assertion, and a value that does not fit in its field raises
 * Bitpack_Overflow. Shifts by MAX_WIDTH or more bits are undefined, so all
 * shifts go through helpers, which treat such shifts the mathematically
 * expected way.
 */

#include <stdbool.h>
#include <stdint.h>
#include "bitpack.h"
#include "except.h"
#include "assert.h"


/**
 * The maximum bits a word can be
 */
#define MAX_WIDTH 64

/**
 * Bitpack_Overflow
 * Exception raised by Bitpack_newu and Bitpack_news when the value to store
 * does not fit in requested width.
 */
const Except_T Bitpack_Overflow = { "Overflow packing bits" };

/**
 * shiftLeft
 * Shift helper: C leaves a shift by MAX_WIDTH or more bits undefined, so this
 * gives mathematically expected answer instead.
 *
 * Parameters:
 *   uint64_t x: The value to shift
 *   unsigned n: The number of bit positions to shift left
 *
 * Returns: x shifted left by n bits, or 0 if n >= MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
static uint64_t shiftLeft(uint64_t x, unsigned n)
{
        // Shifting by whole word size is undefined, so handle it ourselves:
        // shifting every bit out leaves 0
        if (n >= MAX_WIDTH) {
                return 0;
        }

        // Move every bit n places up. Zeros come in at bottom.
        return x << n;
}

/**
 * shiftRightU
 * Shift helper: C leaves a shift by MAX_WIDTH or more bits undefined,
 * so this gives mathematically expected answer instead.
 *
 * Parameters:
 *   uint64_t x: The value to shift
 *   unsigned n: The number of bit positions to shift right
 *
 * Returns: x shifted right by n bits, or 0 if n >= MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
static uint64_t shiftRightU(uint64_t x, unsigned n)
{
        // Same undefined case as shiftLeft: every bit is shifted out
        if (n >= MAX_WIDTH) {
                return 0;
        }

        // Move every bit n places down. Zeros come in at top.
        return x >> n;
}

/**
 * shiftRightS
 * Shift helper: right shift for signed integers
 *
 * Parameters:
 *   int64_t x: The value to shift
 *   unsigned n: The number of bit positions to shift right
 *
 * Returns: x shifted right by n bits with the sign bit copied in.
 *          For n >= MAX_WIDTH, -1 if x is negative and 0 otherwise.
 *
 * Memory clean up for user: Nothing is allocated
 */
static int64_t shiftRightS(int64_t x, unsigned n)
{
        // Shifting every bit out of a signed number leaves only copies of
        // its sign bit: all ones (-1) if negative, all zeros (0) if not
        if (n >= MAX_WIDTH) {
                if (x < 0) {
                        return -1;
                }
                return 0;
        }

        // Move every bit n places down, but copy the sign bit into the top
        // so negatives stay negative
        return x >> n;
}

/**
 * mask
 * Builds a mask of width ones in the low bits
 *
 * Parameters:
 *   unsigned width: The number of one bits, 0 <= width <= MAX_WIDTH
 *
 * Returns: A word whose low width bits are 1 and all others are 0
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
static uint64_t mask(unsigned width)
{
        assert(width <= MAX_WIDTH);

        // ~0 is every bit set to 1. Shifting it right by (MAX_WIDTH - width)
        // pushes all but width of 1s off end, leaving width 1s at bottom
        return shiftRightU(~(uint64_t)0, MAX_WIDTH - width);
}

/**
 * Bitpack_fitsu
 * Tells whether an unsigned value can be represented in width bits
 *
 * Parameters:
 *   uint64_t n: The value to test
 *   unsigned width: The number of bits available, 0 <= width <= MAX_WIDTH
 *
 * Returns: true if 0 <= n < 2^width, false otherwise.
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
bool Bitpack_fitsu(uint64_t n, unsigned width)
{
        assert(width <= MAX_WIDTH);

        // A width-bit field can only hold the low width bits of n
        return shiftRightU(n, width) == 0;
}

/**
 * Bitpack_fitss
 * Tells whether a signed value can be represented in width bits
 * (two's complement)
 *
 * Parameters:
 *   int64_t n: The value to test
 *   unsigned width: The number of bits available, 0 <= width <= MAX_WIDTH
 *
 * Returns: true if -2^(width-1) <= n < 2^(width-1), false otherwise.
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
bool Bitpack_fitss(int64_t n, unsigned width)
{
        assert(width <= MAX_WIDTH);

        // A zero-width field holds nothing, so only 0 fits
        if (width == 0) {
                return n == 0;
        }

        // Fits if only sign bits are left
        int64_t top = shiftRightS(n, width - 1);
        return top == 0 || top == -1;
}

/**
 * Bitpack_getu
 * Extracts an unsigned field from a word
 *
 * Parameters:
 *   uint64_t word: The word to extract from
 *   unsigned width: The width of the field in bits, 0 <= width <= MAX_WIDTH
 *   unsigned lsb: The index of the field's least significant bit
 *
 * Returns: The width-bit field starting at bit lsb, as an unsigned value.
 *          A width of 0 gives 0.
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH or width + lsb > MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
uint64_t Bitpack_getu(uint64_t word, unsigned width, unsigned lsb)
{
        assert(width <= MAX_WIDTH);
        assert(lsb <= MAX_WIDTH - width);

        // Move field to bit 0, keep 'width' bits
        return shiftRightU(word, lsb) & mask(width);
}

/**
 * Bitpack_gets
 * Extracts a signed field from a word
 *
 * Parameters:
 *   uint64_t word: The word to extract from
 *   unsigned width: The width of the field in bits, 0 <= width <= MAX_WIDTH
 *   unsigned lsb: The index of the field's least significant bit
 *
 * Returns: The width-bit field starting at bit lsb, sign-extended to MAX_WIDTH
 *          bits. A width of 0 gives 0.
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH or width + lsb > MAX_WIDTH
 *
 * Memory clean up for user: Nothing is allocated
 */
int64_t Bitpack_gets(uint64_t word, unsigned width, unsigned lsb)
{
        assert(width <= MAX_WIDTH);
        assert(lsb <= MAX_WIDTH - width);

        // Shifting by 64 below would turn leftover bits into -1 or 0,
        // so an empty field is handled here: it is just 0
        if (width == 0) {
                return 0;
        }

        // Move field to top, then back down to sign extend
        return shiftRightS((int64_t) shiftLeft(word, MAX_WIDTH - width - lsb),
                           MAX_WIDTH - width);
}

/**
 * Bitpack_newu
 * Replaces an unsigned field of a word with a new value
 *
 * Parameters:
 *   uint64_t word: The original word
 *   unsigned width: The width of the field in bits, 0 <= width <= MAX_WIDTH
 *   unsigned lsb: The index of the field's least significant bit
 *   uint64_t val: The unsigned value to store in the field
 *
 * Returns: A copy of word with the width-bit field at lsb set to val.
 *          All other bits are unchanged.
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH or width + lsb > MAX_WIDTH
 *   Bitpack_Overflow: If val does not fit in width bits (from Bitpack_fitsu)
 *
 * Memory clean up for user: Nothing is allocated
 */
uint64_t Bitpack_newu(uint64_t word, unsigned width, unsigned lsb, uint64_t val)
{
        assert(width <= MAX_WIDTH);
        assert(lsb <= MAX_WIDTH - width);

        // Value must fit in field
        if (!Bitpack_fitsu(val, width)) {
                RAISE(Bitpack_Overflow);
        }

        // Clear field, then put val in
        return (word & ~shiftLeft(mask(width), lsb)) | shiftLeft(val, lsb);
}

/**
 * Bitpack_news
 * Replaces a field of a word with a new signed value
 *
 * Parameters:
 *   uint64_t word: The original word
 *   unsigned width: The width of the field in bits, 0 <= width <= MAX_WIDTH
 *   unsigned lsb: The index of the field's least significant bit
 *   int64_t val: The signed value to store in the field (two's complement)
 *
 * Returns: A copy of word with the width-bit field at lsb set to val. All
 *          other bits are unchanged.
 *
 * Throws:
 *   Assertion: If width > MAX_WIDTH or width + lsb > MAX_WIDTH
 *   Bitpack_Overflow: If val does not fit in width bits (from Bitpack_fitss)
 *
 * Memory clean up for user: Nothing is allocated
 */
uint64_t Bitpack_news(uint64_t word, unsigned width, unsigned lsb, int64_t val)
{
        assert(width <= MAX_WIDTH);
        assert(lsb <= MAX_WIDTH - width);

        // Value must fit in field
        if (!Bitpack_fitss(val, width)) {
                RAISE(Bitpack_Overflow);
        }

        // Clear field, then put val in (mask off sign bits)
        return (word & ~shiftLeft(mask(width), lsb)) |
               shiftLeft((uint64_t)val & mask(width), lsb);
}

#undef MAX_WIDTH