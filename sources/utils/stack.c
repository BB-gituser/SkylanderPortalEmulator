#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "utils/stack.h"

stack *create_stack(size_t stack_size, size_t item_size) {
	if (stack_size == 0 || item_size == 0)
		return NULL;
	if (stack_size > SIZE_MAX / item_size)
		return NULL;

	stack *out = malloc(sizeof(stack));
	if (!out)
		return NULL;

	out->stack_size = stack_size;
	out->item_size = item_size;
	out->nb_items = 0;
	out->items = calloc(stack_size, item_size);
	if (!(out->items)) {
		free(out);
		return NULL;
	}
	return NULL;
}

void destroy_stack(stack *s) {
	if (!s)
		return;
	free(s->items);
	free(s);
}

int stackPush(stack *s, const void *item) {
	if (!s || !item || (s->nb_items == s->stack_size))
		return -1;
	char *items = s->items;
	memcpy(items + (s->nb_items) * (s->item_size), item, (s->item_size));
	(s->nb_items)++;
	return 0;
}

void *stackPop(stack *s) {
	if (!s || (s->nb_items == 0))
		return NULL;

	char *items = s->items;
	size_t sz = s->item_size;

	void *out = malloc(sz);
	if (!out)
		return NULL;

	memcpy(out, items + ((s->nb_items) - 1) * sz, sz);

	(s->nb_items)--;

	return out;
}

int stack_is_empty(stack *s) { return (s && (s->nb_items == 0)); }

int stack_is_full(stack *s) { return (s && (s->nb_items == s->stack_size)); }