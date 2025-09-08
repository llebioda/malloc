#include "internal_malloc.h"
#include "libft_malloc.h"

static void *malloc_handler(t_config *config, size_t size)
{
    (void)config;
    t_zone_type zone_type = get_zone_type_by_size(size);

    t_zone *zone = get_zone(zone_type, size);
    if (!zone)
        return NULL;

    t_block *block = insert_block(zone, size);
    if (!block)
        return NULL;

    return block_to_ptr(block);
}

void *malloc(size_t size)
{
    if (!lock_mutex())
        return NULL;

    t_config config = CONFIG_INITIALIZER("malloc");

    void *ptr = NULL;

    if (size > 0 && !config.debug.error)
        ptr = malloc_handler(&config, size);

    if (config.debug.print_call_trace)
        debug_print_call(&config, NULL, size, ptr);

    unlock_mutex();
    return ptr;
}

static void free_handler(t_config *config, void *ptr)
{
    t_block *block = ptr_to_block(config, ptr);
    if (!block)
    {
        print_invalid_pointer_error(config, ptr);
        return;
    }

    t_zone *zone = block->zone;
    if (block->prev)
        block->prev->next = block->next;
    else
        zone->blocks = block->next;

    if (block->next)
        block->next->prev = block->prev;

    if (!zone->blocks)
    {
        if (zone->type == LARGE || count_zone_of_type(zone->type) > 1)
            delete_zone(zone);
    }
}

void free(void *ptr)
{
    if (!lock_mutex())
        return;

    t_config config = CONFIG_INITIALIZER("free");

    if (ptr)
        free_handler(&config, ptr);

    if (config.debug.print_call_trace)
        debug_print_call(&config, ptr, 0, NULL);

    unlock_mutex();
}

static void *realloc_handler(t_config *config, void *ptr, size_t size)
{
    if (!ptr)
        return malloc_handler(config, size);

    if (size == 0)
    {
        free_handler(config, ptr);
        return NULL;
    }

    t_block *block = ptr_to_block(config, ptr);
    if (!block)
    {
        print_invalid_pointer_error(config, ptr);
        return NULL;
    }

    size_t size_of_block = block->size - sizeof(t_block);
    if (size <= size_of_block || has_enought_space_after_block(block, size - size_of_block) > 0)
    {
        block->size = size + sizeof(t_block);
        return block_to_ptr(block);
    }

    void *new_ptr = malloc_handler(config, size);
    if (!new_ptr)
        return NULL;

    ft_memcpy(new_ptr, ptr, size_of_block);
    free_handler(config, ptr);
    return new_ptr;
}

void *realloc(void *ptr, size_t size)
{
    if (!lock_mutex())
        return NULL;

    t_config config = CONFIG_INITIALIZER("realloc");

    void *new_ptr = NULL;

    if ((ptr || size > 0) && !config.debug.error)
        new_ptr = realloc_handler(&config, ptr, size);

    if (config.debug.print_call_trace)
        debug_print_call(&config, ptr, size, new_ptr);

    unlock_mutex();
    return new_ptr;
}

void *calloc(size_t nmemb, size_t size)
{
    return ft_calloc(nmemb, size);
}

void *reallocarray(void *ptr, size_t nmemb, size_t size)
{
    return realloc(ptr, nmemb * size);
}
