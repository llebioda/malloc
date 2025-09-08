#include <pthread.h>
#include <stdio.h>
#include "internal_malloc.h"

pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

t_bool lock_mutex(void)
{
    if (pthread_mutex_lock(&g_mutex) != 0)
    {
        perror("pthread_mutex_lock");
        return FALSE;
    }
    return TRUE;
}

void unlock_mutex(void)
{
    pthread_mutex_unlock(&g_mutex);
}

int get_page_size(void)
{
    static int page_size = -1;

    if (page_size == -1)
    {
#ifdef __linux__
        page_size = sysconf(_SC_PAGESIZE);
#else
        page_size = getpagesize();
#endif
    }
    return page_size;
}

t_zone_type get_zone_type_by_size(size_t size)
{
    if (size <= TINY_SIZE)
        return TINY;
    else if (size <= SMALL_SIZE)
        return SMALL;
    return LARGE;
}

size_t count_zone_of_type(t_zone_type zone_type)
{
    t_zone *zone = g_zones;
    size_t count = 0;
    while (zone)
    {
        if (zone->type == zone_type)
            ++count;
        zone = zone->next;
    }
    return count;
}

size_t get_block_count(const t_zone *zone)
{
    size_t count = 0;
    const t_block *block = zone->blocks;
    while (block)
    {
        ++count;
        block = block->next;
    }
    return count;
}

void *block_to_ptr(const t_block *block)
{
    return (void *)block + sizeof(t_block);
}

t_block *ptr_to_block(t_config *config, const void *ptr)
{
    if ((size_t)ptr < sizeof(t_block))
        return NULL;

    t_block *block = (t_block *)((size_t)ptr - sizeof(t_block));

    if ((size_t)block % ALIGNEMENT != 0)
    {
        if (config)
            config->error_context = "misaligned pointer";
        return NULL;
    }

    t_zone *zone = block->zone;
    if (!zone)
    {
        if (config)
            config->error_context = "unknow pointer";
        return NULL;
    }

    t_bool found = FALSE;
    t_zone *tmp_zone = g_zones;
    while (tmp_zone)
    {
        if (tmp_zone == zone)
        {
            found = TRUE;
            break;
        }
        tmp_zone = tmp_zone->next;
    }
    if (!found)
    {
        if (config)
            config->error_context = "unknow pointer";
        return NULL;
    }

    if ((void *)block < (void *)zone || (void *)block + block->size >= (void *)zone + zone->size)
    {
        if (config)
            config->error_context = "out of zone";
        return NULL;
    }

    return block;
}

void print_ptr(const void *ptr, char *buffer)
{
    if (ptr)
    {
        buffer = END_OF_BUFFER(buffer);
        ft_strcat(buffer, "0x");
        ft_puthex_str((size_t)ptr, -1, &(buffer[2]));
    }
    else
        ft_strcat(buffer, "NULL");
}

void print_invalid_pointer_error(t_config *config, const void *ptr)
{
    char buffer[128];
    ft_strcpy(buffer, config->function_name);
    ft_strcat(buffer, "(): invalid pointer: ");
    print_ptr(ptr, buffer);
    if (config && config->error_context)
    {
        ft_strcat(buffer, " (");
        ft_strcat(buffer, config->error_context);
        ft_strcat(buffer, ")");
    }
    ft_strcat(buffer, "\n");
    ft_putstr_fd(buffer, STDERR_FILENO);
}

void ft_putnbr_str(size_t n, char *buf)
{
    char tmp[21];
    int i = 0, j = 0;

    if (n == 0)
    {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }

    while (n > 0)
    {
        tmp[i++] = '0' + (n % 10);
        n /= 10;
    }

    while (i > 0)
        buf[j++] = tmp[--i];
    buf[j] = '\0';
}

void ft_puthex_str(size_t n, int len, char *buf)
{
    int i = 0;

    if (len == 0)
        return;

    if (len < 0)
    {
        size_t t = n;
        len = 1;
        while (t >= 16)
        {
            t /= 16;
            len++;
        }
    }

    for (i = 0; i < len; ++i)
        buf[i] = '0';

    i = len - 1;
    size_t t = n;
    while (t && i >= 0)
    {
        size_t digit = t % 16;
        if (digit <= 9)
            buf[i] = '0' + digit;
        else
            buf[i] = 'A' + digit - 10;
        t /= 16;
        if (i == 0)
            break;
        i--;
    }

    buf[len] = '\0';
}
