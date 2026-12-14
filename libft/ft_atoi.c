#include "libft.h"

static int is_space(int c) { return (c == ' ' || (c >= '\t' && c <= '\r')); }

int ft_atoi(const char *text) {
    int sign = 1;
    int value = 0;

    while (is_space(*text))
        text++;
    if (*text == '-' || *text == '+') {
        if (*text == '-')
            sign = -1;
        text++;
    }
    while (ft_isdigit(*text)) {
        value = value * DECIMAL_BASE + (*text - '0');
        text++;
    }
    return (sign * value);
}
