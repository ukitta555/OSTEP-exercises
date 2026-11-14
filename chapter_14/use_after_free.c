#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

int main() {
    int length = 100;
    int* x = (int*) malloc(length * sizeof(int));
    x[99] = 123; 
    free(x);
    printf("res: %d \n", x[99]);
}