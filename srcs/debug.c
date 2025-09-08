#include "internal_malloc.h"

static t_bool check_env(const char *name)
{
    char *value = getenv(name);
    if (!value)
        return FALSE;

    if (!ft_strcmp_alpha(value, "FALSE") || !ft_strcmp(value, "0"))
        return FALSE;

    return TRUE;
}

t_debug_config get_debug_config(void)
{
    static t_debug_config debug_config = {0};

    if (!debug_config.initialized)
    {
        debug_config.print_call_trace     = check_env("MALLOC_DEBUG_CALL_TRACE");
        debug_config.error                = check_env("MALLOC_DEBUG_ERROR");
        debug_config.show_full_zone       = check_env("MALLOC_DEBUG_SHOW_FULL_ZONE");
        debug_config.show_duplicated_rows = check_env("MALLOC_DEBUG_SHOW_DUPLICATED_ROWS");

        debug_config.initialized = TRUE;
    }

    return debug_config;
}

void debug_print_call(t_config *config, const void *arg_ptr, size_t arg_size, const void *return_ptr)
{
    if (!config)
        return;

    char buffer[128];
    ft_strcpy(buffer, "MALLOC_DEBUG_CALL_TRACE: ");
    ft_strcat(buffer, config->function_name);
    ft_strcat(buffer, "(");

    if (!ft_strcmp(config->function_name, "malloc"))
    {
        ft_putnbr_str(arg_size, END_OF_BUFFER(buffer));
    }
    else if (!ft_strcmp(config->function_name, "free"))
    {
        print_ptr(arg_ptr, buffer);
    }
    else if (!ft_strcmp(config->function_name, "realloc"))
    {
        print_ptr(arg_ptr, buffer);
        ft_strcat(buffer, ", ");
        ft_putnbr_str(arg_size, END_OF_BUFFER(buffer));
    }

    if (!ft_strcmp(config->function_name, "malloc") || !ft_strcmp(config->function_name, "realloc"))
    {
        ft_strcat(buffer, ") = ");
        print_ptr(return_ptr, buffer);
        ft_strcat(buffer, "\n");
    }
    else
        ft_strcat(buffer, ")\n");

    ft_putstr_fd(buffer, STDOUT_FILENO);
}
