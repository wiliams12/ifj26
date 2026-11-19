// Vilém Učík - xucikvi00

/*
Simple stack datatype declaration.
*/

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>

typedef struct {
    int *data;
    int top_index;
    int capacity;
    int sum; // scanner specific, bypasses the need to count the sum repeatably
} IntStack;

bool stack_init(IntStack *s, int initial_capacity);
bool stack_push(IntStack *s, int data);
bool stack_pop(IntStack *s, int *out_lvalue);
bool stack_top_value(const IntStack *s, int *out_value);
void stack_free(IntStack *s);

#endif
