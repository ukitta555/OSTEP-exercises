#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

int main() {
    int length = 100;
    int* x = (int*) malloc(length * sizeof(int));
    x[100] = 0; // OOB
    printf("res: %d \n", x[100]);
    free(x);
}