#include "karels.h"

int how_many_pages_we_need(int sz)
{
    return ((sz - 1)/ PAGE_SIZE) + 1;
}

int get_num_free_page(Allocator_mkk *alctr)
{
    for (int i = 0; i < CNT_USER_PAGE; i++)
    {
        if (alctr->meta_data[i].type == 0) return i;
    }
    return -1;
}

int get_num_n_free_pages(Allocator_mkk* alctr, int size)
{
    for (int i = 0; i < CNT_USER_PAGE; i++)
    {
        if (i + size > CNT_USER_PAGE) return -1;//не нашли и выходим 

        if (alctr->meta_data[i].type == 0)
        {
            uint8_t flag = 0;
            for (int j = i + 1; j - i <= size - 1; j++)
            {
                if (alctr->meta_data[j].type != 0)
                {
                    flag = 1;
                    i = j;
                    break;
                }
            }
            if (flag == 0) return i;
        }
    }
    return -1;
}

void init_allocator_mkk(Allocator_mkk* alctr)
{
    alctr->cnt_byte = CNT_BUFF;
    alctr->cnt_meta_byte = CNT_META_SZ;
    alctr->meta_data = malloc(alctr->cnt_byte);//поменять потом на mmap
    if(alctr->meta_data == NULL)
    {
        perror("init malloc err .. ");
        exit(1);
    }

    alctr->start = (uint8_t*)alctr->meta_data + CNT_META_SZ ;// 4 страницы под метаданные

    for (int i = 0; i < NUM_LISTS; i++) alctr->arr[i] = NULL;
    for (int i = 0; i < CNT_USER_PAGE; i++) 
    {
        alctr->meta_data[i].cnt_occupied_block = 0;
        alctr->meta_data[i].size_block = 0;
        alctr->meta_data[i].type = 0;
    }

}

Allocator_mkk* createMemoryAllocator_mkk(void *realMemory, size_t memory_size)
{
    if (memory_size < CNT_BUFF) return NULL;
    Allocator_mkk* ans = malloc(sizeof(Allocator_mkk));
    if (ans == NULL) 
    {
        perror("mkk malloc err ..");
        exit(1);
    }

    ans->cnt_byte = memory_size;
    ans->cnt_meta_byte = CNT_META_SZ;
    ans->meta_data = realMemory;//поменять потом на mmap


    ans->start = (uint8_t*)ans->meta_data + CNT_META_SZ ;// 8 страницы под метаданные

    for (int i = 0; i < NUM_LISTS; i++) ans->arr[i] = NULL;
    for (int i = 0; i < CNT_USER_PAGE; i++) 
    {
        ans->meta_data[i].cnt_occupied_block = 0;
        ans->meta_data[i].size_block = 0;
        ans->meta_data[i].type = 0;
    }
    return ans;
}


void *my_malloc_mkk(Allocator_mkk *alctr, size_t size)
{
    if (size == 0 || size > alctr->cnt_byte) return NULL;
    void *ans;
    size_t sz_block = get_block_size(size);
    int gli = get_list_index(sz_block);

    if (sz_block <= PAGE_SIZE)//нужно выделить страницу мелких блоков
    {
        if (alctr->arr[gli] == NULL)// блоки такого размера еще не выделялись
        {
            int num_page = get_num_free_page(alctr);
            if (num_page < 0) return NULL;
            alctr->meta_data[num_page].size_block = sz_block;
            alctr->meta_data[num_page].type = 1;
            alctr->meta_data[num_page].cnt_occupied_block = 1;

            int offset = num_page * 4096;       
            if (offset < 0) return NULL;//недостаточно памяти для страницы такого блока
            ans = alctr->start + offset;
            offset += sz_block;
            if (sz_block < PAGE_SIZE)
            {
                for (int i = 0; i < PAGE_SIZE / sz_block - 1; i++)
                {
                    void* vremennoe = alctr->start + offset;
                    offset += sz_block;
                    FreeBlock fb = {alctr->arr[gli]};
                    *(FreeBlock*)vremennoe = fb;
                    alctr->arr[gli] = vremennoe;
                }
            }
        }
        else
        {
            ans = alctr->arr[gli];
            int nump = ((uint8_t*)ans - (uint8_t*)alctr->start) / PAGE_SIZE;
            alctr->meta_data[nump].cnt_occupied_block--;
            alctr->arr[gli] = alctr->arr[gli]->next;
        }
    }
    else//выделение большого объема
    {
        int n = how_many_pages_we_need(size);
        int num_page = get_num_n_free_pages(alctr, n);
        if (num_page < 0) return NULL;
        alctr->meta_data[num_page].type = 2;
        alctr->meta_data[num_page].size_block = n;
        for (int i = num_page + 1; i < num_page + n; i++)
        {
            alctr->meta_data[i].type = 3;
            alctr->meta_data[i].size_block = n;
        }

        ans = alctr->start + num_page * PAGE_SIZE;
    }

    return ((uint8_t*)ans);
} 


void my_free_mkk(Allocator_mkk *alctr, void *ptr)
{
    if (ptr == NULL) return ;
    uint8_t *ans = (uint8_t*)ptr;
    
    int num_page = ((uint8_t*)ptr - (uint8_t*)alctr->start)/ PAGE_SIZE;

    if (alctr->meta_data[num_page].type == 0) return ;
    if (alctr->meta_data[num_page].type == 1)//освобождение маленького блока
    {
        uint8_t index_lista = get_list_index(alctr->meta_data[num_page].size_block);
        FreeBlock *block = (FreeBlock *)ans;
        block->next = alctr->arr[index_lista];
        alctr->arr[index_lista] = block;
        alctr->meta_data[num_page].cnt_occupied_block++;
    }

    else if(alctr->meta_data[num_page].type == 2)// освобождаем несколько блоков сразу
    {
        int n = alctr->meta_data[num_page].size_block;
        for (int i = num_page; i < num_page + n; i++)
        {
            alctr->meta_data[i].type = 0;
            alctr->meta_data[i].size_block = 0;
            alctr->meta_data[i].cnt_occupied_block = 0;
        }
    }
}

void destroy_my_allocator_mkk(Allocator_mkk *alctr)
{
    free(alctr->meta_data);
    free(alctr);    
}

void print_allocator_state_mkk(Allocator_mkk* alctr)
{
    printf("====ALLOCATOR STATE====\n");
    printf("Total memory:      %d bytes\n", alctr->cnt_byte);
    printf("Start ptr: %p\n", (void*)alctr->start);
    printf("start meta ptr: %p\n", (void*)alctr->meta_data);
    // printf("Unallocated:        %d bytes \n\nFreelists\n", (int)(alctr->cnt_byte - (int)alctr->cnt_meta_byte));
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

    printf("\nPrint meta pages: \n");
    for (int i = 0; i < CNT_USER_PAGE/13; i++)
    {
        printf("page num: %d, type: %d, sz block: %ld, cnt occup bl: %d \n", i, alctr->meta_data[i].type, 
            alctr->meta_data[i].size_block, alctr->meta_data[i].cnt_occupied_block);
    }
    printf("======================\n\n\n");
}