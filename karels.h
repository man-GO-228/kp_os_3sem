#ifndef KARELS_H
#define KARELS_H

#define CNT_META_SZ 4096 * 8
#define CNT_USER_PAGE (CNT_BUFF - CNT_META_SZ) / PAGE_SIZE

#include <stdio.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <stdint.h>
#include "allocator.h"

typedef struct TableMetaPages
{
    size_t size_block;
    uint16_t cnt_occupied_block;
    uint8_t type;
}TableMetaPages;

typedef struct Allocator_mkk
{
    struct TableMetaPages* meta_data;
    uint8_t* start;
    int cnt_byte;
    int cnt_meta_byte;
    FreeBlock* arr[NUM_LISTS];
}Allocator_mkk;

int how_many_pages_we_need(int sz);
int get_num_free_page(Allocator_mkk *alctr);
int get_num_n_free_pages(Allocator_mkk* alctr, int size);

void init_allocator_mkk(Allocator_mkk* alctr);
Allocator_mkk* createMemoryAllocator_mkk(void *realMemory, size_t memory_size);
void *my_malloc_mkk(Allocator_mkk *alctr, size_t size);


void my_free_mkk(Allocator_mkk *alctr, void *ptr);
void destroy_my_allocator_mkk(Allocator_mkk *alctr);

void print_allocator_state_mkk(Allocator_mkk* alctr);
#endif