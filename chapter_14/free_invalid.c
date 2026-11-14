#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

int main() {
    int length = 100;
    int* x = (int*) malloc(length * sizeof(int));
    x[50] = 3112314;
    printf("res: %d \n", x[50]);
    free(x + 50);
}