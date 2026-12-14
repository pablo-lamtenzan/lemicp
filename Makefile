NAME		:= lemipc
DISPLAY		:= lemipc_display
CC			:= cc
BOARD_WIDTH	?= 10
BOARD_HEIGHT	?= 10
CFLAGS		:= -Wall -Wextra -Werror -Iinclude -Ilibft -Itests -MMD -MP \
			   -DBOARD_WIDTH_SETTING=$(BOARD_WIDTH) -DBOARD_HEIGHT_SETTING=$(BOARD_HEIGHT)
BUILD		:= build
BOARD_STAMP	:= $(BUILD)/board-$(BOARD_WIDTH)x$(BOARD_HEIGHT)
LIBFT_DIR	:= libft
LIBFT		:= $(LIBFT_DIR)/libft.a
LIBFT_SRCS	:= $(LIBFT_DIR)/ft_atoi.c \
			   $(LIBFT_DIR)/ft_bzero.c \
			   $(LIBFT_DIR)/ft_isdigit.c \
			   $(LIBFT_DIR)/libft.h \
			   $(LIBFT_DIR)/Makefile
SRCS		:= src/board.c \
			   src/ipc.c \
			   src/mailbox.c \
			   src/main.c \
			   src/player.c \
			   src/process.c \
			   src/report.c \
			   src/score.c \
			   src/strategy.c
OBJS		:= $(SRCS:%.c=$(BUILD)/%.o)
DISPLAY_SRCS	:= src/board.c \
			   src/display.c \
			   src/ipc.c \
			   src/process.c \
			   src/report.c \
			   src/score.c
DISPLAY_OBJS	:= $(DISPLAY_SRCS:%.c=$(BUILD)/%.o)
UNIT		:= $(BUILD)/unit
UNIT_SRCS	:= tests/unit.c \
			   src/board.c \
			   src/score.c \
			   src/strategy.c
FORMATTED	:= $(sort $(SRCS) $(DISPLAY_SRCS)) tests/unit.c tests/unit.h include/*.h $(LIBFT_DIR)/*.c $(LIBFT_DIR)/*.h

all: $(NAME)

$(NAME): $(OBJS) $(LIBFT)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LIBFT)

bonus: $(NAME) $(DISPLAY)

$(DISPLAY): $(DISPLAY_OBJS) $(LIBFT)
	$(CC) $(CFLAGS) -o $@ $(DISPLAY_OBJS) $(LIBFT)

$(BOARD_STAMP):
	@mkdir -p $(BUILD)
	@rm -f $(BUILD)/board-*
	@touch $@

$(OBJS) $(DISPLAY_OBJS) $(UNIT): $(BOARD_STAMP)

$(LIBFT): $(LIBFT_SRCS)
	$(MAKE) -C $(LIBFT_DIR)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(UNIT): $(UNIT_SRCS) tests/unit.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $(UNIT_SRCS)

clean:
	$(MAKE) -C $(LIBFT_DIR) clean
	rm -rf $(BUILD)

fclean: clean
	$(MAKE) -C $(LIBFT_DIR) fclean
	rm -f $(NAME) $(DISPLAY)

re: fclean
	$(MAKE) all

unit: $(UNIT)
	./$(UNIT)

test: bonus
	./tests/scenarios.sh

format:
	clang-format -i $(FORMATTED)

format-check:
	clang-format --dry-run --Werror $(FORMATTED)

check: format-check unit test

-include $(OBJS:.o=.d) $(DISPLAY_OBJS:.o=.d) $(UNIT).d

.PHONY: all bonus clean fclean re unit test format format-check check
