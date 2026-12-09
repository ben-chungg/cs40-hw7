/**************************************************************
 *
 *                        segment.h
 *
 *     Assignment: um
 *     Authors:  John Li and Benjamin Chung
 *     Date:     11/25/2026
 *
 *     Interface to the segment module, which represents the UM's
 *     memory.  
 *
 **************************************************************/

#ifndef SEGMENT_H
#define SEGMENT_H

#include <stdint.h> 

typedef struct Segments_T *Segments_T;

Segments_T segments_new(const uint32_t *program, uint32_t length);
void segments_free(Segments_T *s);
uint32_t segments_map(Segments_T s, uint32_t length);
void segments_unmap(Segments_T s, uint32_t id);
uint32_t segments_load(Segments_T s, uint32_t id, uint32_t offset);
void segments_store(Segments_T s, uint32_t id, uint32_t offset,
                         uint32_t value);
void segments_load_program(Segments_T s, uint32_t id);
uint32_t *segments_program(Segments_T s);
uint32_t segments_program_length(Segments_T s);

#endif