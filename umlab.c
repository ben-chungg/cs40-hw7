/*
 * umlab.c
 *
 * Functions to generate UM unit tests. Once complete, this module
 * should be augmented and then linked against umlabwrite.c to produce
 * a unit test writing program.
 *  
 * A unit test is a stream of UM instructions, represented as a Hanson
 * Seq_T of 32-bit words adhering to the UM's instruction format.  
 * 
 * Any additional functions and unit tests written for the lab go
 * here. 
 *  
 */


#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <seq.h>
#include <bitpack.h>


typedef uint32_t Um_instruction;
typedef enum Um_opcode {
        CMOV = 0, SLOAD, SSTORE, ADD, MUL, DIV,
        NAND, HALT, ACTIVATE, INACTIVATE, OUT, IN, LOADP, LV
} Um_opcode;


/* Functions that return the two instruction types */

Um_instruction three_register(Um_opcode op, int ra, int rb, int rc);
Um_instruction loadval(unsigned ra, unsigned val);


/* Wrapper functions for each of the instructions */

static inline Um_instruction halt(void) 
{
        return three_register(HALT, 0, 0, 0);
}

typedef enum Um_register { r0 = 0, r1, r2, r3, r4, r5, r6, r7 } Um_register;

static inline Um_instruction add(Um_register a, Um_register b, Um_register c) 
{
        return three_register(ADD, a, b, c);
}

Um_instruction output(Um_register c);

static inline Um_instruction mul(Um_register a, Um_register b, Um_register c)
{
        return three_register(MUL, a, b, c);
}

static inline Um_instruction divide(Um_register a, Um_register b,
                                    Um_register c)
{
        return three_register(DIV, a, b, c);
}

static inline Um_instruction nand(Um_register a, Um_register b, Um_register c)
{
        return three_register(NAND, a, b, c);
}

static inline Um_instruction cmov(Um_register a, Um_register b, Um_register c)
{
        return three_register(CMOV, a, b, c);
}

static inline Um_instruction input(Um_register c)
{
        return three_register(IN, 0, 0, c);
}

static inline Um_instruction sload(Um_register a, Um_register b, Um_register c)
{
        return three_register(SLOAD, a, b, c);
}

static inline Um_instruction sstore(Um_register a, Um_register b,
                                    Um_register c)
{
        return three_register(SSTORE, a, b, c);
}

static inline Um_instruction map(Um_register b, Um_register c)
{
        return three_register(ACTIVATE, 0, b, c);
}

static inline Um_instruction unmap(Um_register c)
{
        return three_register(INACTIVATE, 0, 0, c);
}

static inline Um_instruction loadp(Um_register b, Um_register c)
{
        return three_register(LOADP, 0, b, c);
}

/* Functions for working with streams */

Um_instruction three_register(Um_opcode op, int ra, int rb, int rc)
{
        Um_instruction word = 0;
        word = Bitpack_newu(word, 4, 28, op);
        word = Bitpack_newu(word, 3, 6, ra);
        word = Bitpack_newu(word, 3, 3, rb);
        word = Bitpack_newu(word, 3, 0, rc);
        return word;
}

Um_instruction loadval(unsigned ra, unsigned val)
{
        Um_instruction word = 0;
        word = Bitpack_newu(word, 4, 28, LV);
        word = Bitpack_newu(word, 3, 25, ra);
        word = Bitpack_newu(word, 25, 0, val);
        return word;
}

Um_instruction output(Um_register c)
{
        return three_register(OUT, 0, 0, c);
}

static inline void append(Seq_T stream, Um_instruction inst)
{
        assert(sizeof(inst) <= sizeof(uintptr_t));
        Seq_addhi(stream, (void *)(uintptr_t)inst);
}

// builds any 32-bit word w in register r
static void load_word(Seq_T stream, Um_register r, Um_register tmp,
                      Um_instruction w)
{
        // r = (w >> 16) * 65536 + (w & 0xFFFF)
        append(stream, loadval(r, w >> 16));
        append(stream, loadval(tmp, 65536));
        append(stream, mul(r, r, tmp));
        append(stream, loadval(tmp, w & 0xFFFF));
        append(stream, add(r, r, tmp));
}

const uint32_t Um_word_width = 32;

void Um_write_sequence(FILE *output, Seq_T stream)
{
        assert(output != NULL && stream != NULL);
        int stream_length = Seq_length(stream);
        for (int i = 0; i < stream_length; i++) {
                Um_instruction inst = (uintptr_t)Seq_remlo(stream);
                for (int lsb = Um_word_width - 8; lsb >= 0; lsb -= 8) {
                        fputc(Bitpack_getu(inst, 8, lsb), output);
                }
        }
      
}


/* Unit tests for the UM */

void build_halt_test(Seq_T stream)
{
        append(stream, halt());
}

void build_output_test(Seq_T stream)
{
        append(stream, loadval(r1, 'H'));
        append(stream, output(r1));
        append(stream, loadval(r1, 'i'));
        append(stream, output(r1));
        append(stream, loadval(r1, '!'));
        append(stream, output(r1));
        append(stream, loadval(r1, '\n'));
        append(stream, output(r1));
        append(stream, halt());
}

void build_math_test(Seq_T stream)
{
        // 48 + 6 = 54
        append(stream, loadval(r1, 48));
        append(stream, loadval(r2, 6));
        append(stream, add(r3, r1, r2));
        append(stream, output(r3));

        // 0xFFFFFFFF + 53 = 52 (mod 2^32)
        append(stream, nand(r4, r0, r0));
        append(stream, loadval(r5, 53));
        append(stream, add(r6, r4, r5));
        append(stream, output(r6));

        // 7 * 9 = 63
        append(stream, loadval(r1, 7));
        append(stream, loadval(r2, 9));
        append(stream, mul(r3, r1, r2));
        append(stream, output(r3));

        // 0xFFFFFFFF * 0xFFFFFFFF + 48 = 49 (mod 2^32)
        append(stream, mul(r3, r4, r4));
        append(stream, loadval(r5, 48));
        append(stream, add(r3, r3, r5));
        append(stream, output(r3));

        // 700 / 7 = 100
        append(stream, loadval(r1, 700));
        append(stream, loadval(r2, 7));
        append(stream, divide(r3, r1, r2));
        append(stream, output(r3));

        // 55 / 10 + 48 = 53
        append(stream, loadval(r1, 55));
        append(stream, loadval(r2, 10));
        append(stream, divide(r3, r1, r2));
        append(stream, loadval(r5, 48));
        append(stream, add(r3, r3, r5));
        append(stream, output(r3));

        // ~(0xFFFFFFFF & 0xFFFFFFFF) + 65 = 65
        append(stream, nand(r3, r4, r4));
        append(stream, loadval(r5, 65));
        append(stream, add(r3, r3, r5));
        append(stream, output(r3));

        // ~~(111 & 124) = 108
        append(stream, loadval(r1, 111));
        append(stream, loadval(r2, 124));
        append(stream, nand(r3, r1, r2));
        append(stream, nand(r3, r3, r3));
        append(stream, output(r3));

        // 0xFFFFFFFF / 16777216 = 255
        append(stream, loadval(r2, 16777216));
        append(stream, divide(r3, r4, r2));
        append(stream, output(r3));

        append(stream, halt());
}

void build_cmov_test(Seq_T stream)
{
        append(stream, loadval(r1, 'A'));
        append(stream, loadval(r2, 'B'));

        // 'A'
        append(stream, cmov(r1, r2, r0));
        append(stream, output(r1));

        // 'B'
        append(stream, loadval(r3, 1));
        append(stream, cmov(r1, r2, r3));
        append(stream, output(r1));

        // 'C'
        append(stream, nand(r4, r0, r0));
        append(stream, loadval(r5, 'C'));
        append(stream, cmov(r1, r5, r4));
        append(stream, output(r1));

        // 'D'
        append(stream, loadval(r6, 16777216));
        append(stream, loadval(r7, 'D'));
        append(stream, cmov(r1, r7, r6));
        append(stream, output(r1));

        append(stream, halt());
}

void build_input_test(Seq_T stream)
{
        append(stream, input(r1));
        append(stream, output(r1));
        append(stream, input(r1));
        append(stream, output(r1));
        append(stream, input(r1));
        append(stream, output(r1));

        append(stream, input(r1));

        // 0xFFFFFFFF + 66 = 65 (mod 2^32), which is 'A'
        append(stream, loadval(r2, 66));
        append(stream, add(r3, r1, r2));
        append(stream, output(r3));

        append(stream, halt());
}

void build_segment_test(Seq_T stream)
{
        append(stream, loadval(r1, 5));
        append(stream, loadval(r2, 16777216));          // 2^24

        // segment 0, word 0 is the load value above: 0xD2000005 / 2^24 = 210
        append(stream, sload(r3, r0, r0));
        append(stream, divide(r3, r3, r2));
        append(stream, output(r3));

        // two segments of 5 words: r4 = A, r5 = B
        append(stream, map(r4, r1));
        append(stream, map(r5, r1));

        // new words are zero: 0 + 48 = 48
        append(stream, loadval(r6, 48));
        append(stream, loadval(r7, 4));
        append(stream, sload(r3, r4, r0));
        append(stream, add(r3, r3, r6));
        append(stream, output(r3));
        append(stream, sload(r3, r5, r7));
        append(stream, add(r3, r3, r6));
        append(stream, output(r3));

        // A[0] = 'X', A[4] = 'Y', B[0] = 'Z'
        append(stream, loadval(r6, 'X'));
        append(stream, sstore(r4, r0, r6));
        append(stream, loadval(r6, 'Y'));
        append(stream, sstore(r4, r7, r6));
        append(stream, loadval(r6, 'Z'));
        append(stream, sstore(r5, r0, r6));


        append(stream, sload(r3, r4, r0));
        append(stream, output(r3));
        append(stream, sload(r3, r4, r7));
        append(stream, output(r3));
        append(stream, sload(r3, r5, r0));
        append(stream, output(r3));

        append(stream, halt());
}

void build_unmap_test(Seq_T stream)
{
        append(stream, loadval(r1, 4));
        append(stream, loadval(r5, 'X'));

        // unmap, map again: new segment is zero
        append(stream, map(r2, r1));
        append(stream, sstore(r2, r0, r5));
        append(stream, unmap(r2));
        append(stream, map(r2, r1));
        append(stream, sload(r4, r2, r0));
        append(stream, loadval(r6, 48));
        append(stream, add(r4, r4, r6));
        append(stream, output(r4));
        append(stream, unmap(r2));

        // unmapping A must not affect B
        append(stream, map(r2, r1));
        append(stream, map(r3, r1));
        append(stream, loadval(r5, 'A'));
        append(stream, sstore(r2, r0, r5));
        append(stream, loadval(r5, 'B'));
        append(stream, sstore(r3, r0, r5));
        append(stream, unmap(r2));
        append(stream, sload(r4, r3, r0));
        append(stream, output(r4));

        // a new segment (may reuse A's id), must not affect B
        append(stream, map(r6, r1));
        append(stream, loadval(r5, 'C'));
        append(stream, sstore(r6, r0, r5));
        append(stream, sload(r4, r3, r0));
        append(stream, output(r4));
        append(stream, sload(r4, r6, r0));
        append(stream, output(r4));

        append(stream, unmap(r3));
        append(stream, unmap(r6));
        append(stream, halt());
}

void build_map_stress_test(Seq_T stream)
{
        unsigned loop_start = (unsigned)Seq_length(stream) + 4;

        append(stream, loadval(r1, 100));
        append(stream, loadval(r2, 50000));
        append(stream, nand(r4, r0, r0));
        append(stream, loadval(r5, loop_start));

        // loop body is 6 instructions, so the exit is loop_start + 6
        append(stream, map(r6, r1));
        append(stream, unmap(r6));
        append(stream, add(r2, r2, r4));                // r2 = r2 - 1
        append(stream, loadval(r7, loop_start + 6));
        append(stream, cmov(r7, r5, r2));               // r2 != 0: r7 = loop_start
        append(stream, loadp(r0, r7));

        append(stream, loadval(r3, '!'));
        append(stream, output(r3));
        append(stream, halt());
}

void build_loadp_jump_test(Seq_T stream)
{
        unsigned target = (unsigned)Seq_length(stream) + 4;

        append(stream, loadval(r1, target));
        append(stream, loadp(r0, r1));
        append(stream, loadval(r2, 'B'));
        append(stream, output(r2));
        append(stream, loadval(r2, 'J'));
        append(stream, output(r2));
        append(stream, halt());
}

void build_loadp_segment_test(Seq_T stream)
{
        // the program to load; we jump to word 2, so 'X' is skipped
        Um_instruction prog[] = {
                loadval(r1, 'X'),
                output(r1),
                loadval(r1, 'L'),
                output(r1),
                halt()
        };
        unsigned len = sizeof(prog) / sizeof(prog[0]);

        append(stream, loadval(r3, len));
        append(stream, map(r4, r3));

        // write the program into the new segment one word at a time
        for (unsigned i = 0; i < len; i++) {
                append(stream, loadval(r7, i));
                load_word(stream, r5, r6, prog[i]);
                append(stream, sstore(r4, r7, r5));
        }

        append(stream, loadval(r2, 2));
        append(stream, loadp(r4, r2));
}