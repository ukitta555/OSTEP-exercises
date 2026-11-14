#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

struct Vector {
    int* array; 
    int length;
    int in_use;
};

void init_vector(struct Vector *x, int length) {
    int* array = (int*) malloc(length * sizeof(int));
    assert(length > 0);
    *x = (struct Vector){ 
        .array = array, 
        .length = length, 
        .in_use = 0
    };
    return ; 
}

void add_element(struct Vector *x, int element) {
    if ((*x).in_use + 1 > (*x).length) {
        int new_length = (*x).length * 2;
        int* array = (int*) realloc(
            (*x).array, 
            new_length * sizeof(int)
        );
        *x = (struct Vector) {
            .array = array,
            .length = new_length,
            .in_use = (*x).in_use
        };
    }
    (*x).array[(*x).in_use] = element;
    (*x).in_use += 1;
}

void print_vector (struct Vector *x) {
    for (int i = 0; i < (*x).in_use; i++) {
        printf("%d ", (*x).array[i]);
    }
    printf("\n");
}




int main() {
    int length = 1;
    struct Vector v;
    init_vector(&v, length);
    add_element(&v, 123);
    add_element(&v, 124);
    add_element(&v, 125);
    add_element(&v, 126);
    add_element(&v, 127);
    print_vector(&v);
    free(v.array);
}