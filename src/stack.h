// Vilém Učík - xucikvi00

/*
Simple stack datatype declaration.
*/

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>

typedef struct {
    int *levels;
    int top_index;
    int capacity;
} IntStack;

bool stack_init(IntStack *s, int initial_capacity);
bool stack_push(IntStack *s, int level);
bool stack_pop(IntStack *s, int *out_level);
bool stack_includes(const IntStack *s, int target_level);
void stack_free(IntStack *s);

#endif