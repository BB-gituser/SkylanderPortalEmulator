#ifndef USB_QUEUE_H
#define USB_QUEUE_H

#include <stddef.h>

typedef struct {
    size_t max_len;
    size_t pos_first;
    size_t item_size;
    void  *items;
} queue;


queue *create_queue(size_t max_len, size_t item_size);

void destroy_queue(queue *q);

int enqueue(queue *q, const void *item);

void *dequeue(queue *q);

int is_empty(queue *q);

#endif // USB_QUEUE_H