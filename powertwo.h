#ifndef POWERTWO_H
#define POWERTWO_H

#include <stdio.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <stdint.h>
#include "allocator.h"

#define HEADER_OFFSET 16
#define OFFSET_POWER 5

typedef struct Allocator_pt
{
    uint8_t* start;
    int cnt_byte;
    size_t offset;
    FreeBlock* arr[NUM_LISTS];
}Allocator_pt;

typedef struct BlockHeader
{
    uint8_t size_block;
}BlockHeader;

void init_allocator_pt(Allocator_pt* alctr);
Allocator_pt* createMemoryAllocator_pt(void *realMemory, size_t memory_size);

void *my_malloc_pt(Allocator_pt *alctr, size_t size);
void my_free_pt(Allocator_pt *alctr, void *ptr);

void destroy_my_allocator_pt(Allocator_pt *alctr);


void print_allocator_state_pt(Allocator_pt* alctr);

#endif