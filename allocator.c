
#include "allocator.h"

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

