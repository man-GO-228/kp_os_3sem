
#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#define CNT_BUFF 1024 * 1024 * 8
#define MAX_SZ_BLICK 1024 * 1024 * 8
#define MIN_SZ_BLICK 32
#define NUM_LISTS 19
#define PAGE_SIZE 4096


typedef struct FreeBlock
{
    struct FreeBlock* next;
}FreeBlock;


int get_block_size(int sz);
int get_list_index(int a);


#endif