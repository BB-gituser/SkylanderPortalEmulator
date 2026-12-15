#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "utils/queue.h"

queue *create_queue(size_t max_len, size_t item_size) {
	if (max_len == 0 || item_size == 0)
		return NULL;
	if (max_len > SIZE_MAX / item_size)
		return NULL;

	queue *out = malloc(sizeof(queue));
	if (!out)
		return NULL;

	out->max_len = max_len;
	out->pos_first = max_len;
	out->item_size = item_size;
	out->items = malloc(item_size * max_len);
	if (!out->items) {
		free(out);
		return NULL;
	}
	return out;
}

void destroy_queue(queue *q) {
	if (!q)
		return;
	free(q->items);
	free(q);
}

int enqueue(queue *q, const void *item) {
	if (!q || !item || (q->pos_first) == 0)
		return -1;
	(q->pos_first)--;
	char *items = q->items;
	memcpy(items + (q->pos_first) * (q->item_size), item, (q->item_size));
	return 0;
}

void *dequeue(queue *q) {
	if (!q || (q->pos_first) == (q->max_len))
		return NULL;

	char *items = q->items;
	size_t sz = q->item_size;

	void *out = malloc(sz);
	if (!out)
		return NULL;

	memcpy(out, items + ((q->max_len) - 1) * sz, sz);

	size_t n = (q->max_len) - (q->pos_first);
	memmove(items + ((q->pos_first) + 1) * sz, items + (q->pos_first) * sz,
			(n - 1) * sz);
	(q->pos_first)++;

	return out;
}

int is_empty(queue *q) {
	if (!q)
		return 0;
	return (q->pos_first) == (q->max_len);
}