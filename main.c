#include <stdio.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <stdint.h>


#define CNT_BUFF 1024 * 1024 * 8
#define MAX_SZ_BLICK 1024 * 1024 * 8
#define MIN_SZ_BLICK 32
#define NUM_LISTS 19
#define PAGE_SIZE 4096 // размер страницы в байтах

#define HEADER_OFFSET 16
#define OFFSET_POWER 5

int get_block_size(int sz)
{
    int pw2 = 32;
    while(pw2 < sz) pw2*=2;
    return pw2;
}

int get_list_index(int a)
{
    if (a == 32) return 0;
    if (a == 64) return 1;
    if (a == 128) return 2;
    if (a == 256) return 3;
    if (a == 512) return 4;
    if (a == 1024) return 5;
    if (a == 2048) return 6;
    if (a == 4 * 1024) return 7;
    if (a == 8 * 1024) return 8;
    if (a == 16 * 1024) return 9;
    if (a == 32 * 1024) return 10;
    if (a == 64 * 1024) return 11;
    if (a == 128 *1024) return 12;
    if (a == 256 *1024) return 13;
    if (a == 512 * 1024) return 14;
    if (a == 1 * 1024 * 1024) return 15;
    if (a == 2 * 1024 * 1024) return 16;
    if (a == 4 * 1024 * 1024) return 17;
    if (a == 8 * 1024 * 1024) return 18;
    return -1;
}

typedef struct FreeBlock
{
    struct FreeBlock* next;
}FreeBlock;

typedef struct Allocator
{
    uint8_t* start;
    int cnt_byte;
    size_t offset;
    FreeBlock* arr[NUM_LISTS];
}Allocator;

typedef struct BlockHeader
{
    uint8_t size_block;
}BlockHeader;

void init_allocator(Allocator* alctr)
{
    alctr->cnt_byte = CNT_BUFF;
    alctr->start = malloc(alctr->cnt_byte);// просим ядро 1024 байт

    if(alctr->start == NULL)
    {
        perror("init malloc err .. ");
        exit(1);
    }
    alctr->offset = 0;

    for (int i = 0; i < NUM_LISTS; i++) alctr->arr[i] = NULL;        
}

void *my_malloc(Allocator *alctr, size_t size)
{
    if (size == 0 || size > alctr->cnt_byte - HEADER_OFFSET) return NULL;
    void *ans;
    size_t sz_block = get_block_size(size + HEADER_OFFSET);
    int gli = get_list_index(sz_block);
    if (alctr->arr[gli] == NULL)// надо выделить блоки
    {
        if (alctr->cnt_byte - alctr->offset < sz_block) return NULL;//недостаточно памяти для блока
        ans = alctr->start + alctr->offset;
        alctr->offset += sz_block;
        if (sz_block < PAGE_SIZE)
        {
            for (int i = 0; i < PAGE_SIZE / sz_block - 1; i++)
            {
                void* vremennoe = alctr->start + alctr->offset;
                alctr->offset += sz_block;
                FreeBlock fb = {alctr->arr[gli]};
                *(FreeBlock*)vremennoe = fb;
                alctr->arr[gli] = vremennoe;
            }
        }
        
    }
    else
    {
        ans = alctr->arr[gli];
        alctr->arr[gli] = alctr->arr[gli]->next;
    }

    BlockHeader head = {gli};
    *(BlockHeader*)ans = head;

    return ((uint8_t*)ans + HEADER_OFFSET);
} 

void my_free(Allocator *alctr, void *ptr)
{
    if (ptr == NULL) return ;
    uint8_t *ans = (uint8_t*)ptr - HEADER_OFFSET;
    BlockHeader header_curr = *(BlockHeader*)ans;
    uint8_t index_lista = header_curr.size_block;
    FreeBlock *block = (FreeBlock *)ans;
    block->next = alctr->arr[index_lista];
    alctr->arr[index_lista] = block;
}

void destroy_my_allocator(Allocator *alctr)
{
    free(alctr->start);
    free(alctr);    
}

void print_allocator_state(Allocator* alctr)
{
    printf("====ALLOCATOR STATE====\n");
    printf("Total memory:      %d bytes\n", alctr->cnt_byte);
    printf("Offset:             %d bytes\n", (int)alctr->offset);
    printf("Start ptr: %p\n", (void*)alctr->start);
    printf("Unallocated:        %d bytes \n\nFreelists\n", (int)(alctr->cnt_byte - (int)alctr->offset));
    FreeBlock *curr_block = alctr->arr[0];
    int pw2 = 32;
    for (int i = 0; i < NUM_LISTS; i++)
    {
        curr_block = alctr->arr[i];
        while(curr_block != NULL)
        {
            printf("[%d]    %p -> ", pw2, (void*)curr_block);
            curr_block = curr_block->next;
        }
        printf("[%d]  %p\n", pw2, NULL);
        pw2 *= 2;
    }
    printf("======================\n\n\n");
}

int main()
{
    int sz = 50;
    Allocator* alctr = malloc(sizeof(Allocator));
    init_allocator(alctr);
    print_allocator_state(alctr);
    uint8_t *a = my_malloc(alctr, 1000);
    print_allocator_state(alctr);
    uint8_t *b = my_malloc(alctr, 1000);
    print_allocator_state(alctr);
    uint8_t *c = my_malloc(alctr, 100000);
    print_allocator_state(alctr);
    uint8_t *d = my_malloc(alctr, 20001);
    print_allocator_state(alctr);

    my_free(alctr, a);
    print_allocator_state(alctr);
    my_free(alctr, b);
    print_allocator_state(alctr);
    my_free(alctr, c);
    print_allocator_state(alctr);
    my_free(alctr, d);
    print_allocator_state(alctr);

    destroy_my_allocator(alctr);
    return 0;
}