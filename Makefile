CC = cc
CFLAGS = -Wall -Wextra -Werror -fPIC

SRCFILES =	malloc.c \
			debug.c \
			show_alloc_mem.c \
			utils.c \
			zone_manager.c

SRCDIR = ./srcs/
SRCS = $(addprefix $(SRCDIR), $(SRCFILES))
OBJDIR = ./build/
OBJS = $(addprefix $(OBJDIR), $(notdir $(SRCFILES:.c=.o)))
DEPS = $(OBJS:.o=.d)

HEADERDIR = ./includes/
INCLUDES = -I $(HEADERDIR)

LIBFT_NAME = libft.a
LIBFT_PATH = ./libft/
LIBFT_LIB = $(LIBFT_PATH)$(LIBFT_NAME)
INCLUDES += -I $(LIBFT_PATH)

LIBS = $(LIBFT_LIB)

ifeq ($(HOSTTYPE),)
	HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

NAME = libft_malloc_$(HOSTTYPE).so

all: $(NAME)

$(NAME): $(LIBFT_LIB) $(OBJS)
	$(CC) $(CFLAGS) -shared -o $(NAME) $(OBJS) $(LIBS)
	ln -fs $(NAME) libft_malloc.so

$(OBJDIR)%.o: $(SRCDIR)%.c | $(OBJDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -MMD -MF $(@:.o=.d) -c $< -o $@

$(OBJDIR):
	@mkdir -p $(OBJDIR)

$(LIBFT_LIB):
	make -C $(LIBFT_PATH)

clean: cleanself
	make clean -C $(LIBFT_PATH)

cleanself:
	rm -f $(OBJS) $(DEPS)

fclean: cleanself
	rm -f $(NAME) libft_malloc.so
	make fclean -C $(LIBFT_PATH)

re: fclean
	$(MAKE) --no-print-directory all

test:
	@cc -o main main.c -L. -lft_malloc
	@LD_LIBRARY_PATH=. ./main || true

strace:
	@cc -o main main.c -L. -lft_malloc
	@LD_LIBRARY_PATH=. strace -e trace=mmap,munmap ./main > /dev/null

-include $(DEPS)

.PHONY: all clean cleanself fclean re test strace