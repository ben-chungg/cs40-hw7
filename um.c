/**************************************************************
 *
 *                          um.c
 *
 *     Assignment: um
 *     Authors:  John Li and Benjamin Chung
 *     Date:     11/25/2026
 *
 *     Driver for the Universal Machine emulator. Checks that the
 *     command line is of the form ./um program.um, then passes the
 *     file name to the executor and returns its result as the exit
 *     status. Prints a usage message to stderr and exits with
 *     EXIT_FAILURE if the command line is invalid. 
 *
 **************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include "executor.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s program.um\n", argv[0]);
        return EXIT_FAILURE;
    }

    return run_um(argv[1]);
}