/**************************************************************
 *
 *                        executor.c
 *
 *     Assignment: um
 *     Authors:  John Li and Benjamin Chung
 *     Date:     11/25/2026
 *
 *     Implementation of the executor module. Reads a .um file
 *     (big-endian 32-bit words) into segment 0, then runs the
 *     fetch-decode-execute loop until the program halts or fails.
 *     Arithmetic, NAND, conditional move, Load Value, and I/O are
 *     handled directly in the loop. Instructions that touch memory
 *     are passed to the segment module, and instruction fields are
 *     decoded with the accessors in operation.h. All memory is
 *     freed before run_um returns.
 *
 **************************************************************/

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "executor.h"
#include "segment.h"
#include "operation.h"

#define NUM_REGISTERS  8
#define BYTES_PER_WORD 4

static Segments_T load_program_file(const char *path);
static int        run(Segments_T segments);

/********** run_um ********
 *
 * Load a program from a .um file and run it until it halts
 *
 * Parameters:
 *      const char *path:  name of the .um file
 *
 * Return: EXIT_SUCCESS if the program ran until the Halt instruction
 *         EXIT_FAILURE otherwise
 *
 * Expects
 *      path is not NULL
 * Notes:
 *      Reads from stdin and writes to stdout for the UM's Input and
 *      Output instructions
 *      Prints a message to stderr if the file cannot be loaded
 *      All segments are freed before returning
 *      Will CRE if malloc, calloc, or realloc fails
 ************************/
int run_um(const char *path)
{
    Segments_T segments = load_program_file(path);
    if (segments == NULL)
        return EXIT_FAILURE;

    int status = run(segments);

    segments_free(&segments);
    return status;
}

/********** load_program_file ********
 *
 * Read a program from a .um file into memory (segment 0 of a new Segments_T)
 *
 * Parameters:
 *      const char *path:  name of the .um file
 *
 * Return: a new Segments_T with the given file's contents stored in 
 *         segment 0
 *         NULL if the file cannot be opened, is empty, not a multiple 
 *         of BYTES_PER_WORD bytes long, or cannot be read in fully
 *
 * Expects
 *      path is not NULL
 * Notes:
 *      Words are read in big-endian
 *      NULL -> a message is printed to stderr and there is nothing to free
 *      The caller must free a with segments_free (if return isn't NULL)
 *      Will CRE if malloc fails, or if segments_new fails
 ************************/
static Segments_T load_program_file(const char *path)
{
    // Open file
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror("Error opening file");
        return NULL;
    }

    // Find the file length by seeking to the end
    long size = -1;
    if (fseek(fp, 0, SEEK_END) == 0)
        size = ftell(fp);
    
    // Reset fp
    fseek(fp, 0, SEEK_SET);

    if (size <= 0 || size % BYTES_PER_WORD != 0) {
        fprintf(stderr, "um: %s is not a valid UM program\n", path);
        fclose(fp);
        return NULL;
    }

    // Read the words (big-endian) into a temporary buffer
    uint32_t words = (uint32_t)(size / BYTES_PER_WORD);
    uint32_t *program = malloc((size_t)words * sizeof(*program));
    assert(program != NULL);

    for (uint32_t i = 0; i < words; i++) {
        uint32_t word = 0;
        for (int k = 0; k < BYTES_PER_WORD; k++) {
            int ch = fgetc(fp);
            if (ch == EOF) {
                fprintf(stderr, "um: error reading %s\n", path);
                fclose(fp);
                free(program);
                return NULL;
            }
            // Make word in big endian order
            word = (word << 8) | (uint32_t)ch;
        }
        program[i] = word;
    }
    fclose(fp);

    // Copy the words into segment 0
    Segments_T segments = segments_new(program, words);
    free(program);
    return segments;
}

/********** run ********
 *
 * Execute program in segment 0 until halt instruction
 *
 * Parameters:
 *      Segments_T segments:  the machine's memory, with the program in
 *                            segment 0
 *
 * Return: EXIT_SUCCESS on the halt instruction
 *         EXIT_FAILURE if an instruction has an invalid opcode
 *
 * Expects
 *      segments is not NULL
 *      segment 0 is not empty
 * Notes:
 *      Caller must free segments
 *      Will CRE if segments_map, segments_new, or Seq/UArray operations
 *      run out of memory
 ************************/
static int run(Segments_T segments)
{
    uint32_t r[NUM_REGISTERS] = {0};
    uint32_t counter = 0;
    uint32_t *program = segments_program(segments);

    while (true) {
        uint32_t word = program[counter];
        counter++;

        switch (get_opcode(word)) {
        case 0:
            // conditional move
            if (r[get_c(word)] != 0)
                    r[get_a(word)] = r[get_b(word)];
            break;
        case 1:
            // segmented load
            r[get_a(word)] = segments_load(segments, r[get_b(word)], r[get_c(word)]);
            break;
        case 2:
            // segmented store
            segments_store(segments, r[get_a(word)], r[get_b(word)], r[get_c(word)]);
            break;
        case 3:
            // addition
            r[get_a(word)] = r[get_b(word)] + r[get_c(word)];
            break;
        case 4:
            // multiplication
            r[get_a(word)] = r[get_b(word)] * r[get_c(word)];
            break;
        case 5:
            // division
            r[get_a(word)] = r[get_b(word)] / r[get_c(word)];
            break;
        case 6:
            // bitwise NAND
            r[get_a(word)] = ~(r[get_b(word)] & r[get_c(word)]);
            break;
        case 7:
            // halt
            return EXIT_SUCCESS;
        case 8:
            // map segment
            r[get_b(word)] = segments_map(segments, r[get_c(word)]);
            break;
        case 9:
            // unmap segment
            segments_unmap(segments, r[get_c(word)]);
            break;
        case 10:
            // output
            putc((int)r[get_c(word)], stdout);
            break;
        case 11:
            // input
        {
            int ch = getc(stdin);
            r[get_c(word)] = (ch == EOF) ? ~(uint32_t)0 : (uint32_t)ch;
            break;
        }
        case 12:
            // load program
        {
            int b = get_b(word);
            if (r[b] != 0) {
                segments_load_program(segments, r[b]);
                program = segments_program(segments);
            }
            counter = r[get_c(word)];
            break;
        }
        case 13:
            // load value
            r[get_load_a(word)] = get_value(word);
            break;
        default:
            return EXIT_FAILURE;
        }
    }
}