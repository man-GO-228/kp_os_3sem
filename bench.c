#define _GNU_SOURCE
#include "powertwo.h"
#include "karels.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>

#define N 100000

static size_t sizes[N];
static void *blocks[N];

static long long now_ns(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0)
    {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (long long)t.tv_sec * 1000000000LL + t.tv_nsec;
}

// Сколько полезных байтов помещается в буфер до первого отказа.
static void check_capacity(void *memory, bool power_two)
{
    Allocator_pt *pt = NULL;
    Allocator_mkk *mkk = NULL;
    if (power_two)
        pt = createMemoryAllocator_pt(memory, CNT_BUFF);
    else
        mkk = createMemoryAllocator_mkk(memory, CNT_BUFF);

    size_t bytes = 0;
    size_t count = 0;
    while (count < N)
    {
        void *ptr = power_two ? my_malloc_pt(pt, sizes[count])
                              : my_malloc_mkk(mkk, sizes[count]);
        if (ptr == NULL)
            break;
        bytes += sizes[count];
        count++;
    }

    printf("  Успешных выделений: %zu%s\n", count, count == N ? " (без отказа)" : "");
    printf("  Полезная память: %zu из %zu байт\n", bytes, (size_t)(CNT_BUFF));
    printf("  Фактор использования: %.2f%%\n", 100.0 * bytes / (CNT_BUFF));

    // Буфер получен через mmap. Здесь освобождаем только саму структуру.
    free(pt);
    free(mkk);
}

static int run_test(bool power_two, size_t batch_size)
{
    void *memory = mmap(NULL, CNT_BUFF, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED)
    {
        perror("mmap");
        return 1;
    }

    printf("\n%s\n", power_two ? "Блоки 2^n" : "Мак-Кьюзик — Карелс");
    check_capacity(memory, power_two);

    // Для замера скорости начинаем с пустого аллокатора.
    Allocator_pt *pt = NULL;
    Allocator_mkk *mkk = NULL;
    if (power_two)
        pt = createMemoryAllocator_pt(memory, CNT_BUFF);
    else
        mkk = createMemoryAllocator_mkk(memory, CNT_BUFF);

    long long alloc_ns = 0;
    long long free_ns = 0;
    size_t done = 0;
    bool warmup = true;
    int status = 0;

    // Засекаем время целой серии, чтобы не вызывать таймер для каждого блока.
    while (done < N)
    {
        size_t count = batch_size;
        if (count > N - done)
            count = N - done;

        long long start = now_ns();
        for (size_t i = 0; i < count; i++)
        {
            size_t size = sizes[done + i];
            blocks[i] = power_two ? my_malloc_pt(pt, size) : my_malloc_mkk(mkk, size);
        }
        long long after_alloc = now_ns();

        // Если серия не поместилась, сравнивать время двух аллокаторов нельзя.
        for (size_t i = 0; i < count; i++)
        {
            if (blocks[i] == NULL)
            {
                fprintf(stderr, "Отказ на запросе %zu. Уменьши размер серии.\n", done + i + 1);
                status = 1;
                goto cleanup;
            }
        }

        long long before_free = now_ns();
        for (size_t i = 0; i < count; i++)
        {
            if (power_two)
                my_free_pt(pt, blocks[i]);
            else
                my_free_mkk(mkk, blocks[i]);
        }
        long long after_free = now_ns();

        // Первую серию выполняем для прогрева и затем повторяем с замером.
        if (warmup)
        {
            warmup = false;
            continue;
        }
        alloc_ns += after_alloc - start;
        free_ns += after_free - before_free;
        done += count;
    }

    printf("  Выделение:    %8.2f нс/блок (%d операций)\n", (double)alloc_ns / N, N);
    printf("  Освобождение: %8.2f нс/блок (%d операций)\n", (double)free_ns / N, N);

cleanup:
    free(pt);
    free(mkk);
    if (munmap(memory, CNT_BUFF) != 0)
    {
        perror("munmap");
        return 1;
    }
    return status;
}

int main(void)
{
    srand(42);
    // Оба аллокатора получают одни и те же размеры в одном порядке.
    for (size_t i = 0; i < N; i++)
        sizes[i] = 1 + rand() % 4096;

    printf("=== 1–4096 байт, серии по 1000 блоков ===\n");
    if (run_test(true, 1000) || run_test(false, 1000))
        return 1;

    for (size_t i = 0; i < N; i++)
        sizes[i] = 4097 + rand() % (65536 - 4096);

    printf("\n=== 4097–65536 байт, серии по 100 блоков ===\n");
    if (run_test(true, 100) || run_test(false, 100))
        return 1;

    return 0;
}
