// Vilém Učík - xucikvi00

/*
Simple stack datatype implementation.
- implemented as a dynamic array
*/

#include "stack.h"
#include <stdio.h>
#include <stdlib.h>

bool stack_init(IntStack *s, int initial_capacity) {
    if (initial_capacity <= 0) {
        fprintf(stderr,
                "Internal error: invalid parameter value for an internal "
                "structure.");
        exit(99);
    }

    s->levels = malloc(initial_capacity * sizeof(int));
    if (s->levels == NULL) {
        return false;
    }

    s->top_index = -1; // -1 for an empty stack
    s->capacity = initial_capacity;
    return true;
}

bool stack_push(IntStack *s, int level) {
    if (s->top_index >= s->capacity - 1) {
        int new_capacity = s->capacity * 2;

        int *new_levels = realloc(s->levels, new_capacity * sizeof(int));
        if (new_levels == NULL) {
            return false;
        }

        s->levels = new_levels;
        s->capacity = new_capacity;
    }

    s->top_index++;
    s->levels[s->top_index] = level;
    return true;
}

bool stack_pop(IntStack *s, int *out_level) {
    if (s->top_index < 0) {
        return false;
    }
    *out_level = s->levels[s->top_index];
    s->top_index--;
    return true;
}

bool stack_includes(const IntStack *s, int target_level) {
    for (int i = s->top_index; i >= 0; i--) {
        if (s->levels[i] == target_level) {
            return true;
        }
    }
    return false;
}

void stack_free(IntStack *s) {
    if (s->levels != NULL) {
        free(s->levels);
        s->levels = NULL;
    }
    s->top_index = -1;
    s->capacity = 0;
}