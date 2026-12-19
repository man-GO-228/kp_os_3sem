#include "powertwo.h"

void init_allocator_pt(Allocator_pt* alctr)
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

Allocator_pt* createMemoryAllocator_pt(void *realMemory, size_t memory_size)
{
    Allocator_pt* ans = malloc(sizeof(Allocator_pt));
    if(ans == NULL)
    {
        perror("ans malloc err .. ");
        exit(1);
    }
    ans->start = realMemory;
    ans->cnt_byte = memory_size;
    ans->offset = 0;
    for (int i = 0; i < NUM_LISTS; i++) ans->arr[i] = NULL;
    return ans;
}

void *my_malloc_pt(Allocator_pt *alctr, size_t size)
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

void my_free_pt(Allocator_pt *alctr, void *ptr)
{
    if (ptr == NULL) return ;
    uint8_t *ans = (uint8_t*)ptr - HEADER_OFFSET;
    BlockHeader header_curr = *(BlockHeader*)ans;
    uint8_t index_lista = header_curr.size_block;
    FreeBlock *block = (FreeBlock *)ans;
    block->next = alctr->arr[index_lista];
    alctr->arr[index_lista] = block;
}

void destroy_my_allocator_pt(Allocator_pt *alctr)
{
    free(alctr->start);
    free(alctr);    
}


void print_allocator_state_pt(Allocator_pt* alctr)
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