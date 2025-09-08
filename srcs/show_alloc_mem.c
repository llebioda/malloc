#include "internal_malloc.h"
#include "color.h"

#define SWAP_PTR(a, b) do { void *tmp = (a);  (a) = (b); (b) = tmp; } while (0)

void show_alloc_mem(void)
{
    if (!lock_mutex())
        return;

    char write_buffer[128];

    sort_zone();
    const t_zone *zone = g_zones;
    size_t total_bytes_allocated = 0;
    while (zone)
    {
        write_buffer[0] = '\0';
        if (zone->type == TINY)
            ft_strcat(write_buffer, "TINY : ");
        else if (zone->type == SMALL)
            ft_strcat(write_buffer, "SMALL : ");
        else
            ft_strcat(write_buffer, "LARGE : ");

        print_ptr(zone, write_buffer);
        ft_strcat(write_buffer, "\n");
        ft_putstr_fd(write_buffer, STDOUT_FILENO);

        const t_block *block = zone->blocks;
        while (block)
        {
            write_buffer[0] = '\0';
            size_t block_size = block->size - sizeof(t_block);
            total_bytes_allocated += block_size;

            print_ptr((void *)block + sizeof(t_block), write_buffer);
            ft_strcat(write_buffer, " - ");
            print_ptr((void *)block + block->size, write_buffer);
            ft_strcat(write_buffer, " : ");
            ft_putnbr_str(block_size, END_OF_BUFFER(write_buffer));
            ft_strcat(write_buffer, block_size <= 1 ? " byte\n" : " bytes\n");

            ft_putstr_fd(write_buffer, STDOUT_FILENO);
            block = block->next;
        }

        zone = zone->next;
    }

    write_buffer[0] = '\0';
    ft_strcat(write_buffer, "Total : ");
    ft_putnbr_str(total_bytes_allocated, END_OF_BUFFER(write_buffer));
    ft_strcat(write_buffer, total_bytes_allocated <= 1 ? " byte\n" : " bytes\n");
    ft_putstr_fd(write_buffer, STDOUT_FILENO);

    unlock_mutex();
}

static t_bool is_in_block_header(size_t offset, const t_zone *zone, const t_block *next_block)
{
    if (!zone || !next_block)
        return FALSE;
    size_t relative_block_location = (size_t)next_block - (size_t)zone;
    return offset >= relative_block_location
        && offset < relative_block_location + sizeof(t_block);
}

static t_bool is_in_block_aligned_area(size_t offset, const t_zone *zone, const t_block *next_block)
{
    if (!zone || !next_block)
        return FALSE;
    size_t relative_block_location = (size_t)next_block - (size_t)zone;
    return offset >= relative_block_location + next_block->size;
}

static void replace_current_color(char *write_buffer, char current_color[static 16], char *color)
{
    if (ft_strcmp(current_color, color))
    {
        ft_strcpy(current_color, color);
        ft_strcat(write_buffer, color);
    }
}

static void set_color(char *write_buffer, size_t offset, const t_zone *zone, const t_block *next_block, char current_color[static 16])
{
    if (offset < sizeof(t_zone))
        replace_current_color(write_buffer, current_color, BLUE_COLOR);
    else if (!next_block)
        replace_current_color(write_buffer, current_color, GRAY_COLOR);
    else if (is_in_block_header(offset, zone, next_block))
        replace_current_color(write_buffer, current_color, GREEN_COLOR);
    else if (is_in_block_aligned_area(offset, zone, next_block))
        replace_current_color(write_buffer, current_color, ORANGE_COLOR);
    else if ((offset == (size_t)next_block - (size_t)zone + sizeof(t_block)) || offset == sizeof(t_zone))
        replace_current_color(write_buffer, current_color, RESET_COLOR);
}

void show_alloc_mem_ex(void)
{
    if (!lock_mutex())
        return;
    
    t_debug_config debug_config = get_debug_config();

    char write_buffer[256];
    char current_color[16];
    ft_bzero(current_color, sizeof(current_color));

    char mem_buffer[32];
    char *buffer = mem_buffer;
    char *prev_buffer = mem_buffer + 16;

    t_bool previous_is_duplicated = FALSE;

    sort_zone();
    const t_zone *zone = g_zones;
    while (zone)
    {
        if (zone != g_zones)
        {
            write_buffer[0] = '\n';
            write_buffer[1] = '\0';
        }
        else
            write_buffer[0] = '\0';

        ft_strcat(write_buffer, PURPLE_COLOR);
        if (zone->type == TINY)
            ft_strcat(write_buffer, "TINY : ");
        else if (zone->type == SMALL)
            ft_strcat(write_buffer, "SMALL : ");
        else
            ft_strcat(write_buffer, "LARGE : ");

        print_ptr(zone, write_buffer);
        ft_strcat(write_buffer, " - ");
        print_ptr((void *)zone + zone->size, write_buffer);
        ft_strcat(write_buffer, " | total size = ");
        ft_putnbr_str(zone->size, END_OF_BUFFER(write_buffer));
        ft_strcat(write_buffer, " | block count = ");
        ft_putnbr_str(get_block_count(zone), END_OF_BUFFER(write_buffer));
        ft_strcat(write_buffer, RESET_COLOR "\n");

        ft_putstr_fd(write_buffer, STDOUT_FILENO);

        const t_block *next_block = zone->blocks;
        size_t offset = 0;
        while (offset < zone->size)
        {
            if (!debug_config.show_full_zone && !next_block && offset >= sizeof(t_zone))
            {
                ft_putstr_fd(GRAY_COLOR "................\n", STDOUT_FILENO);
                break;
            }

            ft_memcpy(buffer, (void*)zone + offset, 16);

            if (!debug_config.show_duplicated_rows && offset > 0 && ft_memcmp(buffer, prev_buffer, 16) == 0)
            {
                if (!previous_is_duplicated)
                {
                    write(STDOUT_FILENO, "*\n", 2);
                    previous_is_duplicated = TRUE;
                }
            }
            else
            {
                previous_is_duplicated = FALSE;

                write_buffer[0] = '\0';
                ft_strcat(write_buffer, CYAN_COLOR);
                ft_puthex_str(offset, 8, END_OF_BUFFER(write_buffer));
                ft_strcat(write_buffer, RESET_COLOR "  ");

                for (int i = 0; i < 16; i++)
                {
                    if (i > 0)
                        ft_strcat(write_buffer, " ");
                    set_color(write_buffer, offset + i, zone, next_block, current_color);
                    ft_puthex_str(buffer[i], 2, END_OF_BUFFER(write_buffer));
                }
                replace_current_color(write_buffer, current_color, RESET_COLOR);
                ft_strcat(write_buffer, "  |");

                for (int i = 0; i < 16; i++)
                {
                    set_color(write_buffer, offset + i, zone, next_block, current_color);
                    ft_strncat(write_buffer, ft_isprint(buffer[i]) ? &(buffer[i]) : ".", 1);
                }

                replace_current_color(write_buffer, current_color, RESET_COLOR);
                ft_strcat(write_buffer, "|\n");

                ft_putstr_fd(write_buffer, STDOUT_FILENO);
            }

            if (next_block && ((size_t)next_block + next_block->size) <= ((size_t)zone + offset + 16))
                next_block = next_block->next;

            SWAP_PTR(buffer, prev_buffer);

            offset += 16;
        }

        write_buffer[0] = '\0';
        ft_strcat(write_buffer, CYAN_COLOR);
        ft_puthex_str(zone->size, 8, END_OF_BUFFER(write_buffer));
        ft_strcat(write_buffer, RESET_COLOR "\n");
        ft_putstr_fd(write_buffer, STDOUT_FILENO);

        zone = zone->next;
    }

    unlock_mutex();
}
