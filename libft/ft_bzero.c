#include "libft.h"

void ft_bzero(void *memory, size_t size) {
    unsigned char *byte = memory;

    while (size > 0) {
        *byte = 0;
        byte++;
        size--;
    }
}
