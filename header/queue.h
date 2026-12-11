#ifndef QUEUE_H
#define QUEUE_H

#include <stdatomic.h>
#include<stdint.h>

#ifndef QUEUE_DATA_TYPE
#define QUEUE_DATA_TYPE uint8_t
#endif

#ifndef QUEUE_MAX_SIZE
#define QUEUE_MAX_SIZE 10
#endif

typedef enum {
    QUEUE_ERROR = 0,
    QUEUE_OK = 1
} QueueStatus;

typedef struct Queue Queue;

struct Queue {
    atomic_int_least32_t rear;
    atomic_int_least32_t front;
    QUEUE_DATA_TYPE buffer[QUEUE_MAX_SIZE];
    QueueStatus (*push)(Queue *q, const QUEUE_DATA_TYPE *value);
    QueueStatus (*pop)(Queue *q, QUEUE_DATA_TYPE *outValue);
};

QueueStatus Queue_init(Queue *q);

#endif