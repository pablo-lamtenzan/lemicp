NAME	:= libft.a
CC		:= cc
CFLAGS	:= -Wall -Wextra -Werror
SRCS	:= ft_atoi.c \
		   ft_bzero.c \
		   ft_isdigit.c
OBJS	:= $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	ar rcs $@ $^

%.o: %.c libft.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
