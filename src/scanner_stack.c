// Vilém Učík - xucikvi00

/*
Simple stack datatype implementation.
- implemented as a dynamic array
*/

#include "scanner_stack.h"
#include <stdio.h>
#include <stdlib.h>

bool stack_init(IntStack *s, int initial_capacity) {
    if (initial_capacity <= 0) {
        fprintf(stderr,
                "Internal error: invalid parameter value for an internal "
                "structure.");
        exit(99);
    }

    s->data = malloc(initial_capacity * sizeof(int));
    if (s->data == NULL) {
        return false;
    }

    s->top_index = -1; // -1 for an empty stack
    s->capacity = initial_capacity;
    s->sum = 0;
    return true;
}

bool stack_push(IntStack *s, int value) {
    if (s->top_index >= s->capacity - 1) {
        int new_capacity = s->capacity * 2;

        int *new_data = realloc(s->data, new_capacity * sizeof(int));
        if (new_data == NULL) {
            return false;
        }

        s->data = new_data;
        s->capacity = new_capacity;
    }

    s->top_index++;
    s->data[s->top_index] = value;
    s->sum += value;
    return true;
}

bool stack_pop(IntStack *s, int *out_value) {
    if (s->top_index < 0) {
        return false;
    }
    s->sum -= s->data[s->top_index];
    *out_value = s->data[s->top_index];
    s->top_index--;

    return true;
}

bool stack_top_value(const IntStack *s, int *out_value) {
    // get the top value without popping
    if (s->top_index < 0) {
        return false;
    }
    *out_value = s->data[s->top_index];

    return true;
}

void stack_free(IntStack *s) {
    if (s->data != NULL) {
        free(s->data);
        s->data = NULL;
    }
    s->top_index = -1;
    s->capacity = 0;
    s->sum = 0;
}
