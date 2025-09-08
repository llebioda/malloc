#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "./includes/libft_malloc.h"

static void separator(void)
{
    write(STDOUT_FILENO, "\n| *\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/*\\_/* |\n\n", 68);
}

int main(void)
{
    show_alloc_mem_ex();

    free(NULL);
    free((void*)0x400F00);

    free(realloc(malloc(42), 1));
    free(realloc(malloc(1025), 1));

    separator();

    {
        int *arr = malloc(5 * sizeof(int));
        if (!arr)
        {
            printf("Allocation failed\n");
            return 1;
        }

        for (int i = 0; i < 5; i++)
        {
            arr[i] = i * 10;
            printf("arr[%d] = %d\n", i, arr[i]);
        }

        show_alloc_mem_ex();

        arr = realloc(arr, 10 * sizeof(int));
        if (!arr)
        {
            printf("Reallocation failed\n");
            return 1;
        }

        for (int i = 5; i < 10; i++)
            arr[i] = i * 10;

        for (int i = 0; i < 10; i++)
            printf("arr[%d] = %d\n", i, arr[i]);

        free(arr);
    }

    separator();

    {
        for (size_t i = 0; i < 1000; i++)
        {
            void *a = malloc(16);
            free(a);
        }

        show_alloc_mem_ex();
    }

    separator();

    {
        void *a[6];
        for (size_t i = 0; i < 6; i++)
            a[i] = malloc(5 - i);

        void *b[4];
        for (size_t i = 0; i < 4; i++)
            b[i] = malloc(i * 64 + (i * i * i) * 16 + 21);

        char *c = malloc(1024 * 1024);
        c[0] = 0x42;
        c[1] = 'A';
        c[2] = '?';
        c[15] = '=';
        c[16] = 42;

        show_alloc_mem_ex();

    separator();

        for (size_t i = 0; i < 6; i++)
            free(a[i]);
        free(b[0]);

        show_alloc_mem_ex();

        for (size_t i = 1; i < 4; i++)
            free(b[i]);

        free(c);
    }

    separator();

    show_alloc_mem_ex();

    return 0;
}
