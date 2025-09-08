#include <sys/mman.h>
#include "internal_malloc.h"

t_zone *g_zones = NULL;

__attribute__((destructor))
static void uninit_zones(void)
{
    t_zone *zone = g_zones;
    g_zones = NULL;
    t_zone *next_zone = NULL;
    while (zone)
    {
        next_zone = zone->next;
        munmap(zone, zone->size);
        zone = next_zone;
    }
}

// If there is enough space, return the start position for the new possible block, else 0
size_t has_enought_space_after_block(const t_block *block, size_t needed_size)
{
    size_t current_block_end = ALIGN_TO((size_t)block + block->size, ALIGNEMENT);
    size_t next_block_start = block->next ? ((size_t)block->next) : ((size_t)block->zone + block->zone->size);
    if (next_block_start - current_block_end >= needed_size)
        return current_block_end;
    return 0;
}

t_bool check_if_space_available(const t_zone *zone, size_t total_size)
{
    if (!zone)
        return FALSE;

    t_block *block = zone->blocks;
    if (!block)
        return zone->size - sizeof(t_zone) >= total_size;

    size_t zone_header_end = (size_t)zone + sizeof(t_zone);
    if ((size_t)block - zone_header_end >= total_size)
        return TRUE;

    while (block)
    {
        if (has_enought_space_after_block(block, total_size) > 0)
            return TRUE;
        block = block->next;
    }
    return FALSE;
}

static t_zone *create_new_zone(t_zone_type zone_type, size_t zone_size)
{
    zone_size = ALIGN_TO(zone_size, get_page_size());
    t_zone *zone = (t_zone *)mmap(NULL, zone_size, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (!zone)
        return NULL;

    zone->type = zone_type;
    zone->size = zone_size;
    zone->blocks = NULL;
    zone->next = NULL;

    if (!g_zones)
        g_zones = zone;
    else
    {
        t_zone *tmp_zone = g_zones;
        while (tmp_zone && tmp_zone->next)
            tmp_zone = tmp_zone->next;
        if (tmp_zone)
            tmp_zone->next = zone;
    }

    return zone;
}

t_bool delete_zone(t_zone *zone)
{
    if (!zone)
        return FALSE;

    if (g_zones == zone)
        g_zones = zone->next;
    else
    {
        t_zone *prev = g_zones;
        while (prev && prev->next != zone)
            prev = prev->next;
        if (prev && prev->next == zone)
            prev->next = zone->next;
    }

    return munmap(zone, zone->size) == 0;
}

t_zone *get_zone(t_zone_type zone_type, size_t size)
{
    size_t block_size = size + sizeof(t_block);

    t_zone *zone;
    if (zone_type != LARGE)
    {
        zone = g_zones;
        while (zone)
        {
            if (zone->type == zone_type)
            {
                if (check_if_space_available(zone, block_size))
                    return zone;
            }
            zone = zone->next;
        }
    }

    size_t zone_size;
    if (zone_type == TINY)       zone_size = sizeof(t_zone) + (ALIGN_TO(TINY_SIZE + sizeof(t_block), ALIGNEMENT)) * MIN_BLOCKS_PER_ZONE;
    else if (zone_type == SMALL) zone_size = sizeof(t_zone) + (ALIGN_TO(SMALL_SIZE + sizeof(t_block), ALIGNEMENT)) * MIN_BLOCKS_PER_ZONE;
    else                         zone_size = sizeof(t_zone) + block_size;

    return create_new_zone(zone_type, zone_size);
}

t_block *insert_block(t_zone *zone, size_t size)
{
    if (!zone)
        return NULL;

    size_t block_size = size + sizeof(t_block);

    size_t insertion_location = 0;
    size_t zone_header_end = (size_t)zone + sizeof(t_zone);
    t_block *block = zone->blocks;
    t_block *prev_block = NULL;
    t_block *next_block = NULL;

    if (!block || (size_t)block - zone_header_end >= block_size)
    {
        insertion_location = zone_header_end;
        next_block = block;
        prev_block = NULL;
    }
    else
    {
        while (block)
        {
            size_t current_block_end = has_enought_space_after_block(block, block_size);
            if (current_block_end > 0)
            {
                insertion_location = current_block_end;
                prev_block = block;
                next_block = block->next;
                break;
            }
            block = block->next;
        }
    }

    if (insertion_location < zone_header_end)
        return NULL;

    t_block *new_block = (t_block *)insertion_location;
    new_block->size = block_size;
    new_block->zone = zone;
    new_block->prev = prev_block;
    new_block->next = next_block;

    if (prev_block)
        prev_block->next = new_block;
    else
        zone->blocks = new_block;

    if (next_block)
        next_block->prev = new_block;

    return new_block;
}

void sort_zone(void)
{
    t_zone *sorted;
    t_zone *curr;
    t_zone *tmp;

    if (!g_zones)
        return;

    sorted = NULL;
    while (g_zones)
    {
        curr = g_zones;
        g_zones = g_zones->next;
        if (!sorted || (size_t)curr - (size_t)sorted <= 0)
        {
            curr->next = sorted;
            sorted = curr;
            continue;
        }
        tmp = sorted;
        while (tmp->next && (size_t)curr - (size_t)tmp->next > 0)
            tmp = tmp->next;
        curr->next = tmp->next;
        tmp->next = curr;
    }
    g_zones = sorted;
}
