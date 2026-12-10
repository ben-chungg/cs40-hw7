/**************************************************************
 *
 *                        segment.c
 *
 *     Assignment: um
 *     Authors:  John Li and Benjamin Chung
 *     Date:     11/25/2026
 *
 *     Implementation of the segment module. Segments are stored in
 *     a table indexed by segment id, where each entry is a
 *     Hanson UArray_T of 32-bit words (or NULL if unmapped). The
 *     table doubles in size when it is full. Unmapped ids
 *     are kept in a Hanson Seq_T and reused by later map
 *     operations, and a counter that contains the next id that
 *     have never been used. Loading a program replaces segment 0 with a
 *     copy of another segment, and does nothing when that segment
 *     is segment 0 itself. segments_free frees every segment,
 *     the table, and the sequence.
 *
 **************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <seq.h>
#include <string.h>
#include "segment.h"

#define INITIAL_CAPACITY 16

typedef struct {
    uint32_t length;
    uint32_t words[];
} Segment;

struct Segments_T {
    Segment **table;
    uint32_t capacity; 
    uint32_t next_id; 
    Seq_T free_ids; 
};

static Segment *segment_new(uint32_t length){
    Segment *seg = calloc(1, sizeof(*seg) + (size_t)length * sizeof(uint32_t));
    assert(seg != NULL);
    seg->length = length;
    return seg; 
}

/********** grow_table ********
 *
 * Enlarge the segment table so that id is a valid index
 *
 * Parameters:
 *      Segments_T s:  the segments structure whose table is grown
 *      uint32_t id:   the id that must fit in the table
 *
 * Return: none
 *
 * Expects
 *      s is not NULL
 *      id >= s->capacity (the table is currently too small)
 * Notes:
 *      Capacity is doubled until it is greater than id
 *      New table entries are set to NULL (unmapped)
 *      Will CRE if s is NULL
 *      Will CRE if realloc fails
 ************************/
static void grow_table(Segments_T s, uint32_t id)
{
    uint32_t new_capacity = s->capacity;
    while(new_capacity <= id){
        new_capacity *= 2;
    }
    Segment **new_table = realloc(s->table, new_capacity * sizeof(*new_table));
    assert(new_table != NULL);
    for(uint32_t i = s->capacity; i < new_capacity; i++){
        new_table[i] = NULL;
    }
    s->table = new_table;
    s->capacity = new_capacity; 
}

/********** segments_new ********
 *
 * Create a segments structure whose segment 0 holds a copy of a program
 *
 * Parameters:
 *      const uint32_t *program:  the words of the program
 *      uint32_t length:          number of words in program
 *
 * Return: a new Segments_T in which segment 0 is mapped and contains the
 *         length words of program, and no other segment is mapped
 *
 * Expects
 *      length fits in an int
 * Notes:
 *      The caller must free the result with segments_free
 *      Will CRE if malloc or calloc fails
 *      Will CRE if length is too large for UArray_new
 *      If length is 0, segment 0 is empty and segments_program would CRE
 ************************/
Segments_T segments_new(const uint32_t *program, uint32_t length)
{
    Segments_T s = malloc(sizeof(*s));
    assert(s != NULL);
    s->capacity = INITIAL_CAPACITY;
    s->table = calloc(s->capacity, sizeof(*s->table));
    assert(s->table != NULL);

    Segment *zero = segment_new(length);
    memcpy(zero->words, program, (size_t)length * sizeof(*program));
    s->table[0] = zero;
    s->next_id = 1;
    s->free_ids = Seq_new(0);
    return s;
}

/********** segments_free ********
 *
 * Free all memory used by a segments structure
 *
 * Parameters:
 *      Segments_T *s:  address of the segments structure to free
 *
 * Return: none
 *
 * Expects
 *      s and *s must not be NULL
 * Notes:
 *      Frees every mapped segment, the list of reusable ids, the
 *      table, and the structure itself
 *      Sets *s to NULL
 *      Will CRE if s or *s is NULL
 ************************/
void segments_free(Segments_T *s)
{
    assert(s != NULL && *s != NULL);
    for(uint32_t i = 0; i < (*s)->next_id; i++){
        free((*s)->table[i]);
    }
    Seq_free(&(*s)->free_ids);
    free((*s)->table);
    free(*s);
    *s = NULL;
}

/********** segments_map ********
 *
 * Create a new segment of zeroed words and return its id
 *
 * Parameters:
 *      Segments_T s:     the segments structure to map into
 *      uint32_t length:  number of words in the new segment
 *
 * Return: the id of the new segment, which is never 0 and is not
 *         the id of any currently mapped segment
 *
 * Expects
 *      s is not NULL
 *      length fits in an int
 * Notes:
 *      Every word in the new segment is 0
 *      An id from a previously unmapped segment is reused if one
 *      exists
 *      The table grows when a new id does not fit
 *      Will CRE if s is NULL
 *      Will CRE if memory allocation fails
 ************************/
uint32_t segments_map(Segments_T s, uint32_t length)
{
    uint32_t id;

    if (Seq_length(s->free_ids) > 0) {
        id = (uint32_t)(uintptr_t)Seq_remhi(s->free_ids);
    } else {
        id = s->next_id;
        s->next_id++;
        if (id >= s->capacity) {
            grow_table(s, id);
        }
    }

    s->table[id] = segment_new(length);
    return id;
}

/********** segments_unmap ********
 *
 * Unmap a segment and free its words
 *
 * Parameters:
 *      Segments_T s:  the segments structure
 *      uint32_t id:   id of the segment to unmap
 *
 * Return: none
 *
 * Expects
 *      id is mapped and is not 0
 * Notes:
 *      The id is saved so a later segments_map can reuse it
 *      Unmapping segment 0/an unmapped segment is an unchecked runtime error
 *      Will CRE if the segment at id is NULL
 ************************/
void segments_unmap(Segments_T s, uint32_t id)
{
    free(s->table[id]);
    s->table[id] = NULL;
    Seq_addhi(s->free_ids, (void *)(uintptr_t)id);
}

/********** segments_load ********
 *
 * Return the word at a given offset in a segment
 *
 * Parameters:
 *      Segments_T s:     the segments structure
 *      uint32_t id:      id of the segment to read
 *      uint32_t offset:  index of the word within the segment
 *
 * Return: the word stored at $m[id][offset]
 *
 * Expects
 *      id is mapped
 *      offset is less than the length of the segment
 * Notes:
 *      Will CRE if the segment at id is NULL or offset is out of range
 ************************/
uint32_t segments_load(Segments_T s, uint32_t id, uint32_t offset)
{
   return s->table[id]->words[offset];
}

/********** segments_store ********
 *
 * Store a word at a given offset in a segment
 *
 * Parameters:
 *      Segments_T s:     the segments structure
 *      uint32_t id:      id of the segment to write
 *      uint32_t offset:  index of the word within the segment
 *      uint32_t value:   the word to store
 *
 * Return: none
 *
 * Expects
 *      id is mapped
 *      offset is less than the length of the segment
 * Notes:
 *      Will CRE if the segment at id is NULL or offset is out of range
 ************************/
void segments_store(Segments_T s, uint32_t id, uint32_t offset,
                         uint32_t value)
{
    s->table[id]->words[offset] = value;
}
/********** segments_load_program ********
 *
 * Replace segment 0 with a duplicate of another segment
 *
 * Parameters:
 *      Segments_T s:  the segments structure
 *      uint32_t id:   id of the segment to duplicate
 *
 * Return: none
 *
 * Expects
 *      id is mapped
 * Notes:
 *      If id is 0, nothing is done
 *      Will CRE if the segment at id is NULL
 *      Will CRE if memory allocation fails
 ************************/
void segments_load_program(Segments_T s, uint32_t id)
{
    if(id == 0){
        return;
    }

    uint32_t length = s->table[id]->length;
    Segment *copy = segment_new(length);
    memcpy(copy->words, s->table[id]->words, (size_t)length * sizeof(uint32_t));
    free(s->table[0]);
    s->table[0] = copy;
}

/********** segments_program ********
 *
 * Return a pointer to the first word of segment 0
 *
 * Parameters:
 *      Segments_T s:  the segments structure
 *
 * Return: pointer to the words of segment 0
 *
 * Expects
 *      s is not NULL
 *      segment 0 has at least one word
 * Notes:
 *      Will CRE if segment 0 is empty
 ************************/
uint32_t *segments_program(Segments_T s)
{
    return s->table[0]->words;
}

/********** segments_program_length ********
 *
 * Return the number of words in segment 0
 *
 * Parameters:
 *      Segments_T s:  the segments structure
 *
 * Return: the number of words in segment 0
 *
 * Expects
 *      s is not NULL
 ************************/
uint32_t segments_program_length(Segments_T s)
{
    return s->table[0]->length;
}