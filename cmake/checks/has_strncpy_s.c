#include <string.h>

int main(void) {
    char dest[10];
    char src[10] = "123456789";
    strncpy_s(dest, 10, src, 10);
    return 0;
}
