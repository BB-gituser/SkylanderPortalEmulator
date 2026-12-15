#ifndef UTILS_STACK_H
#define UTILS_STACK_H

#include <stddef.h>

typedef struct {
    size_t stack_size;
    size_t item_size;
    void  *items;
    size_t nb_items;
} stack;

stack *create_stack(size_t stack_size, size_t item_size);

void destroy_stack(stack *s);

int enstack(stack *s, const void *item);

void *unstack(stack *s);

int stack_is_empty(stack *s);

int stack_is_full(stack *s);
#endif