ifeq ($(HOSTTYPE),)
HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

NAME       = libft_malloc_$(HOSTTYPE).so
LINK       = libft_malloc.so

SRCS_DIR   = src
OBJS_DIR   = .objs
HEADER_DIR = includes
LIBFT_DIR  = libft
LIBFT      = $(LIBFT_DIR)/libft.a

SRCS       = $(SRCS_DIR)/api.c \
			 $(SRCS_DIR)/alloc.c \
			 $(SRCS_DIR)/zone.c \
			 $(SRCS_DIR)/block.c \
			 $(SRCS_DIR)/debug.c \
			 $(SRCS_DIR)/show.c \
			 $(SRCS_DIR)/env.c

OBJS       = $(SRCS:$(SRCS_DIR)/%.c=$(OBJS_DIR)/%.o)

CC         = cc
CFLAGS     = -Wall -Wextra -Werror -fPIC -pthread -g3
INCLUDES   = -I $(HEADER_DIR) -I $(LIBFT_DIR)/includes

YELLOW     = \033[1;33m
GREEN      = \033[1;32m
RESET      = \033[0m
UP         = "\033[A"
CUT        = "\033[K"

all: $(NAME)

$(LIBFT): FORCE
	@$(MAKE) --no-print-directory -C $(LIBFT_DIR) CFLAGS="-Wall -Wextra -Werror -fPIC"

$(OBJS_DIR)/%.o: $(SRCS_DIR)/%.c $(HEADER_DIR)/ft_malloc.h $(HEADER_DIR)/internal.h
	@mkdir -p $(@D)
	@echo "$(YELLOW)Compiling [$<]$(RESET)"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@printf $(UP)$(CUT)

$(NAME): $(OBJS) $(LIBFT)
	@echo "$(YELLOW)Linking [$@]$(RESET)"
	@$(CC) -shared -o $@ $(OBJS) $(LIBFT) -pthread -Wl,--version-script=exports.map
	@ln -sf $(NAME) $(LINK)
	@printf $(UP)$(CUT)
	@echo "$(GREEN)$(NAME) compiled!$(RESET)"

test: all ./tests/test.c
	@$(CC) $(INCLUDES) $(CFLAGS) ./tests/test.c -o test \
		-L. -lft_malloc $(LIBFT) -Wl,-rpath,'$$ORIGIN'
	@echo "$(GREEN)test_malloc compiled!$(RESET)"

clean:
	@$(MAKE) --no-print-directory -C $(LIBFT_DIR) clean
	@rm -rf $(OBJS_DIR)
	@echo "$(GREEN)object files deleted!$(RESET)"

fclean: clean
	@$(MAKE) --no-print-directory -C $(LIBFT_DIR) fclean
	@rm -f $(NAME) $(LINK) test_malloc
	@echo "$(GREEN)$(NAME) deleted!$(RESET)"

re: fclean all

FORCE:
.PHONY: all clean fclean re test FORCE