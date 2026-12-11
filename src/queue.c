#include "queue.h"
#include <stddef.h>

static uint8_t Queue_isInited(Queue *q);
static QueueStatus Queue_push(Queue *q, const QUEUE_DATA_TYPE *value);
static QueueStatus Queue_pop(Queue *q, QUEUE_DATA_TYPE *outValue);

/**
 * @brief Check whether a Queue struct has been initialized via Queue_init().
 *
 * Verifies that @p q is non-NULL and that both function pointers point to
 * this module's static queue implementation.
 *
 * @param q Pointer to the Queue instance to check.
 * @return @c 1 if initialized, @c 0 otherwise.
 */
static uint8_t Queue_isInited(Queue *q) {
    if (q == NULL)
        return 0;

    return (q->push == Queue_push && q->pop == Queue_pop);
}

/**
 * @brief Push a single element onto the rear of the circular queue.
 *
 * Fails and leaves the queue unchanged if @p q is NULL, uninitialized,
 * @p value is NULL, or the queue is already full (usable capacity is
 * @c QUEUE_MAX_SIZE - 1 elements).
 *
 * @param q     Pointer to an initialized Queue instance.
 * @param value Pointer to the element value to enqueue.
 * @return @ref QUEUE_OK on success, @ref QUEUE_ERROR otherwise.
 */
static QueueStatus Queue_push(Queue *q, const QUEUE_DATA_TYPE *value) {
    if (Queue_isInited(q) == 0 || value == NULL)
        return QUEUE_ERROR;

    int32_t rearIndex = atomic_load_explicit(&q->rear, memory_order_acquire);
    int32_t frontIndex = atomic_load_explicit(&q->front, memory_order_acquire);

    if ((rearIndex + 1) % QUEUE_MAX_SIZE == frontIndex) {
        return QUEUE_ERROR; // Buffer full
    }

    int32_t current = rearIndex;
    int32_t next = (current + 1) % QUEUE_MAX_SIZE;
    q->buffer[current] = *value;
    atomic_store_explicit(&q->rear, next, memory_order_release);
    return QUEUE_OK;
}

/**
 * @brief Remove the front element from the circular queue into @p outValue.
 *
 * Advances @c front modulo @ref QUEUE_MAX_SIZE (matching @c rear when the
 * queue becomes empty). Does not modify @p outValue or advance @c front on
 * failure.
 *
 * @param q        Pointer to an initialized Queue instance.
 * @param outValue Destination pointer where the dequeued element is written.
 * @return @ref QUEUE_OK on success, @ref QUEUE_ERROR if @p q is NULL,
 *         uninitialized, empty, or @p outValue is NULL.
 */
static QueueStatus Queue_pop(Queue *q, QUEUE_DATA_TYPE *outValue) {
    if (Queue_isInited(q) == 0 || outValue == NULL)
        return QUEUE_ERROR;
    
    int32_t frontIndex = atomic_load_explicit(&q->front, memory_order_acquire);
    int32_t rearIndex = atomic_load_explicit(&q->rear,memory_order_acquire);
    
    if (frontIndex == rearIndex)
        return QUEUE_ERROR;

    *outValue = q->buffer[frontIndex];
    int32_t nextFrontIndex = (frontIndex + 1) % QUEUE_MAX_SIZE;
    atomic_store_explicit(&q->front, nextFrontIndex, memory_order_release);
    return QUEUE_OK;
}


/**
 * @brief Initialize a Queue instance to an empty state and bind its operations.
 *
 * Verifies that @p q is non-NULL and that @c front and @c rear atomic indices
 * are lock-free on the target platform before initializing indices to @c 0
 * and assigning @c push and @c pop function pointers.
 *
 * @param q Pointer to the Queue instance to initialize.
 * @return @ref QUEUE_OK if initialized successfully, @ref QUEUE_ERROR if @p q
 *         is NULL or indices are not lock-free.
 */
QueueStatus Queue_init(Queue *q) {
    if (q == NULL)
        return QUEUE_ERROR;

    if (!atomic_is_lock_free(&q->rear) || !atomic_is_lock_free(&q->front))
        return QUEUE_ERROR;

    atomic_init(&q->rear, 0);
    atomic_init(&q->front, 0);
    q->push = Queue_push;
    q->pop = Queue_pop;
    return QUEUE_OK;
}
