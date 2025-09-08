#ifndef INTERNAL_MALLOC_H
# define INTERNAL_MALLOC_H
# include <unistd.h>
# include "libft_malloc.h"
# include "libft.h"

# define MIN_BLOCKS_PER_ZONE 100

# define TINY_SIZE 32
# define SMALL_SIZE 1024

# define ALIGNEMENT 16

# define ALIGN_TO(size, alignement) \
    (((size) + (alignement) - 1) & ~((alignement) - 1))

# define END_OF_BUFFER(buffer) &(buffer[ft_strlen(buffer)])

typedef char t_bool;

# define FALSE 0
# define TRUE 1

typedef enum e_zone_type
{
    TINY,
    SMALL,
    LARGE
}   t_zone_type;

typedef struct s_debug_config
{
    t_bool initialized;
    // Print how call of malloc, realloc and free with the arguments and return value
    t_bool print_call_trace;
    // Fail all malloc and realloc (return NULL)
    t_bool error;
    // Show the unused area of all zone with show_alloc_mem_ex()
    t_bool show_full_zone;
    // Show the duplicated rows of show_alloc_mem_ex()
    t_bool show_duplicated_rows;
}   t_debug_config;

typedef struct s_config
{
    char *function_name;
    char *error_context;
    t_debug_config debug;
}   t_config;

# define CONFIG_INITIALIZER(function_name) { function_name, NULL, get_debug_config() }

struct s_zone;

typedef struct __attribute__((aligned(ALIGNEMENT))) s_block
{
    size_t          size;
    struct s_zone   *zone;
    struct s_block  *prev;
    struct s_block  *next;
}   t_block;

typedef struct __attribute__((aligned(ALIGNEMENT))) s_zone
{
    t_zone_type     type;
    size_t          size;
    t_block         *blocks;
    struct s_zone   *next;
}   t_zone;

extern t_zone *g_zones;

t_debug_config  get_debug_config(void);
void            debug_print_call(t_config *config, const void *arg_ptr, size_t arg_size, const void *return_ptr);

t_bool          lock_mutex(void);
void            unlock_mutex(void);
int             get_page_size(void);

t_zone_type     get_zone_type_by_size(size_t size);
size_t          count_zone_of_type(t_zone_type zone_type);
size_t          get_block_count(const t_zone *zone);
void            *block_to_ptr(const t_block *block);
t_block         *ptr_to_block(t_config *config, const void *ptr);
void            print_ptr(const void *ptr, char *buffer);
void            print_invalid_pointer_error(t_config *config, const void *ptr);

size_t          has_enought_space_after_block(const t_block *block, size_t needed_size);
t_bool          check_if_space_available(const t_zone *zone, size_t total_size);
t_bool          delete_zone(t_zone *zone);
t_zone          *get_zone(t_zone_type zone_type, size_t size);
t_block         *insert_block(t_zone *zone, size_t size);
void            sort_zone(void);

void            ft_putnbr_str(size_t n, char *buf);
void            ft_puthex_str(size_t n, int len, char *buf);

#endif