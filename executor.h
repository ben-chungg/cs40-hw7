/**************************************************************
 *
 *                        executor.h
 *
 *     Assignment: um
 *     Authors:  John Li and Benjamin Chung
 *     Date:     11/25/2026
 *
 *     Interface to the executor module. The only exported function,
 *     run_um, loads a UM program from a file and runs it to
 *     completion. Everything else hidden inside the implementation. 
 *
 **************************************************************/

#ifndef EXECUTOR_H
#define EXECUTOR_H

int run_um(const char *path);

#endif