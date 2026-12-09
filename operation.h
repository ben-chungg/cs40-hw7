/**************************************************************
 *
 *                       operation.h
 *
 *     Assignment: um
 *     Authors:  John Li and Benjamin Chung
 *     Date:     11/25/2026
 *
 *     Static inline functions that decode a 32-bit UM instruction
 *     word: the opcode (bits 28-31), registers A, B, and C (bits
 *     6-8, 3-5, and 0-2), and, for Load Value (opcode 13), its
 *     register A (bits 25-27) and 25-bit value. 
 *
 **************************************************************/

#ifndef OPERATION_H
#define OPERATION_H

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "except.h"
#include "assert.h"

#define MAX_WIDTH 64

const Except_T Bitpack_Overflow = { "Overflow packing bits" };

static uint64_t shiftRightU(uint64_t x, unsigned n)
{
        // Same undefined case as shiftLeft: every bit is shifted out
        if (n >= MAX_WIDTH) {
                return 0;
        }

        // Move every bit n places down. Zeros come in at top.
        return x >> n;
}
static uint64_t mask(unsigned width)
{
        assert(width <= MAX_WIDTH);

        // ~0 is every bit set to 1. Shifting it right by (MAX_WIDTH - width)
        // pushes all but width of 1s off end, leaving width 1s at bottom
        return shiftRightU(~(uint64_t)0, MAX_WIDTH - width);
}
static inline uint64_t Bitpack_getu(uint64_t word, unsigned width, unsigned lsb)
{
        assert(width <= MAX_WIDTH);
        assert(lsb <= MAX_WIDTH - width);

        // Move field to bit 0, keep 'width' bits
        return shiftRightU(word, lsb) & mask(width);
}

/********** get_opcode ********
 *
 * Extract the opcode from a UM instruction word
 *
 * Parameters:
 *      uint32_t word:  the instruction word
 *
 * Return: the opcode, the value in bits 28-31 of word (0 to 15)
 *
 * Expects
 *      Nothing; any 32-bit word is accepted
 * Notes:
 *      Will not CRE, since the field is always within a 32-bit word
 ************************/
static inline uint32_t get_opcode(uint32_t word)
{
    return Bitpack_getu(word, 4, 28);
}

/********** get_a ********
 *
 * Extract register A from a three-register instruction word
 *
 * Parameters:
 *      uint32_t word:  the instruction word
 *
 * Return: the register number in bits 6-8 of word (0 to 7)
 *
 * Expects
 *      word codes for a three-register instruction (opcode 0 to 12)
 * Notes:
 *      Does not modify word and allocates nothing
 ************************/
static inline uint32_t get_a(uint32_t word) 
{
    return Bitpack_getu(word, 3, 6);
}

/********** get_b ********
 *
 * Extract register B from a three-register instruction word
 *
 * Parameters:
 *      uint32_t word:  the instruction word
 *
 * Return: the register number in bits 3-5 of word (0 to 7)
 *
 * Expects
 *      word codes for a three-register instruction (opcode 0 to 12)
 * Notes:
 *      Does not modify word and allocates nothing
 ************************/
static inline uint32_t get_b(uint32_t word)
{
    return Bitpack_getu(word, 3, 3);
}

/********** get_c ********
 *
 * Extract register C from a three-register instruction word
 *
 * Parameters:
 *      uint32_t word:  the instruction word
 *
 * Return: the register number in bits 0-2 of word (0 to 7)
 *
 * Expects
 *      word codes for a three-register instruction (opcode 0 to 12)
 * Notes:
 *      Does not modify word and allocates nothing
 ************************/
static inline uint32_t get_c(uint32_t word)
{
    return Bitpack_getu(word, 3, 0);
}

/********** get_load_a ********
 *
 * Extract register A from a Load Value instruction word
 *
 * Parameters:
 *      uint32_t word:  the instruction word
 *
 * Return: the register number in bits 25-27 of word (0 to 7)
 *
 * Expects
 *      word codes for Load Value (opcode 13)
 * Notes:
 *      Does not modify word and allocates nothing
 ************************/
static inline uint32_t get_load_a(uint32_t word)
{
    return Bitpack_getu(word, 3, 25);
}

/********** get_value ********
 *
 * Extract the immediate value from a Load Value instruction word
 *
 * Parameters:
 *      uint32_t word:  the instruction word
 *
 * Return: the unsigned 25-bit value in bits 0-24 of word
 *
 * Expects
 *      word codes for Load Value (opcode 13)
 * Notes:
 *      Does not modify word and allocates nothing
 ************************/
static inline uint32_t get_value(uint32_t word)
{
    return Bitpack_getu(word, 25, 0);
}

#endif