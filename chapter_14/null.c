#include <stddef.h>
#include <stdio.h>

int main() {
    int x = 3;
    int* ptr_x = &x;
    ptr_x = NULL;
    int res = *ptr_x;
    printf("res: %d", res);
}