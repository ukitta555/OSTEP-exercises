#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

int main() {
    int* x = (int*) malloc(sizeof(int));
    printf("res: %p \n", (void *) x);
}