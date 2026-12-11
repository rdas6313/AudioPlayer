#include "unity.h"
#include "queue.c"
#include <pthread.h>
#include <string.h>

#define USABLE_CAPACITY (QUEUE_MAX_SIZE - 1U)

static Queue q;

void setUp(void)
{
    memset(&q, 0, sizeof(q));
    TEST_ASSERT_EQUAL(QUEUE_OK, Queue_init(&q));
}

void tearDown(void)
{
}

/* 1. Tests for Queue_init and Queue_isInited */

void test_Queue_init_ShouldSetZeroIndicesAndBindMethodPointers(void)
{
    Queue localQueue;
    memset(&localQueue, 0xA5, sizeof(localQueue));

    QueueStatus status = Queue_init(&localQueue);

    TEST_ASSERT_EQUAL(QUEUE_OK, status);
    TEST_ASSERT_EQUAL_INT32(0, atomic_load(&localQueue.front));
    TEST_ASSERT_EQUAL_INT32(0, atomic_load(&localQueue.rear));
    TEST_ASSERT_EQUAL_PTR(Queue_push, localQueue.push);
    TEST_ASSERT_EQUAL_PTR(Queue_pop, localQueue.pop);
    TEST_ASSERT_EQUAL_UINT8(1U, Queue_isInited(&localQueue));
}

void test_Queue_init_ShouldReturnError_WhenPointerIsNull(void)
{
    TEST_ASSERT_EQUAL(QUEUE_ERROR, Queue_init(NULL));
}

void test_Queue_isInited_ShouldReturnZero_WhenPointerIsNull(void)
{
    TEST_ASSERT_EQUAL_UINT8(0U, Queue_isInited(NULL));
}

void test_Queue_isInited_ShouldReturnZero_WhenStructIsUninitialized(void)
{
    Queue uninitQueue;
    memset(&uninitQueue, 0, sizeof(uninitQueue));

    TEST_ASSERT_EQUAL_UINT8(0U, Queue_isInited(&uninitQueue));
}

void test_Queue_isInited_ShouldReturnZero_WhenAnyMethodPointerDiffers(void)
{
    Queue modifiedQueue;
    TEST_ASSERT_EQUAL(QUEUE_OK, Queue_init(&modifiedQueue));
    modifiedQueue.pop = NULL;
    TEST_ASSERT_EQUAL_UINT8(0U, Queue_isInited(&modifiedQueue));

    TEST_ASSERT_EQUAL(QUEUE_OK, Queue_init(&modifiedQueue));
    modifiedQueue.push = NULL;
    TEST_ASSERT_EQUAL_UINT8(0U, Queue_isInited(&modifiedQueue));
}

/* 2. Tests for Queue_push and Queue_pop */

void test_Queue_pushAndPop_ShouldPreserveFifoOrderAndReturnOk(void)
{
    const QUEUE_DATA_TYPE v0 = 0x00U;
    const QUEUE_DATA_TYPE v1 = 0x11U;
    const QUEUE_DATA_TYPE v2 = 0xFFU;
    QUEUE_DATA_TYPE val = 0xAAU;

    TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &v0));
    TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &v1));
    TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &v2));

    TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &val));
    TEST_ASSERT_EQUAL_HEX8(0x00U, val);

    TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &val));
    TEST_ASSERT_EQUAL_HEX8(0x11U, val);

    TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &val));
    TEST_ASSERT_EQUAL_HEX8(0xFFU, val);

    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &val));
    TEST_ASSERT_EQUAL_INT32(atomic_load(&q.front), atomic_load(&q.rear));
}

void test_Queue_push_ShouldReturnErrorAndLeaveQueueEmpty_WhenValuePointerIsNull(void)
{
    int32_t frontBefore = atomic_load(&q.front);
    int32_t rearBefore = atomic_load(&q.rear);
    QUEUE_DATA_TYPE outValue = 0U;

    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.push(&q, NULL));
    TEST_ASSERT_EQUAL_INT32(frontBefore, atomic_load(&q.front));
    TEST_ASSERT_EQUAL_INT32(rearBefore, atomic_load(&q.rear));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));
}

void test_Queue_pop_ShouldReturnErrorAndPreserveOutput_WhenEmpty(void)
{
    int32_t frontBefore = atomic_load(&q.front);
    int32_t rearBefore = atomic_load(&q.rear);
    QUEUE_DATA_TYPE outValue = 0xA5U;

    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));
    TEST_ASSERT_EQUAL_HEX8(0xA5U, outValue);
    TEST_ASSERT_EQUAL_INT32(frontBefore, atomic_load(&q.front));
    TEST_ASSERT_EQUAL_INT32(rearBefore, atomic_load(&q.rear));
}

void test_Queue_pop_ShouldReturnErrorAndNotConsumeItem_WhenOutPointerIsNull(void)
{
    const QUEUE_DATA_TYPE v = 0x7EU;
    QUEUE_DATA_TYPE outValue = 0U;

    TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &v));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, NULL));

    /* Queued item must still be intact */
    TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
    TEST_ASSERT_EQUAL_HEX8(0x7EU, outValue);
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));
}

void test_Queue_push_ShouldReturnErrorAndIgnoreExtraValues_WhenQueueIsFull(void)
{
    const QUEUE_DATA_TYPE extra1 = 0xFEU;
    const QUEUE_DATA_TYPE extra2 = 0xFFU;
    QUEUE_DATA_TYPE outValue = 0U;

    for (uint8_t i = 0U; i < USABLE_CAPACITY; i++)
    {
        QUEUE_DATA_TYPE val = (QUEUE_DATA_TYPE)(i + 10U);
        TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &val));
    }

    /* Attempt overflow push */
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.push(&q, &extra1));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.push(&q, &extra2));

    for (uint8_t i = 0U; i < USABLE_CAPACITY; i++)
    {
        TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
        TEST_ASSERT_EQUAL_UINT8((uint8_t)(i + 10U), outValue);
    }
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));
}

void test_Queue_pushAndPop_ShouldMaintainFifoOrderAcrossWrapAround(void)
{
    const QUEUE_DATA_TYPE overflowVal = 0x99U;
    QUEUE_DATA_TYPE outValue = 0U;

    for (uint8_t i = 0U; i < USABLE_CAPACITY; i++)
    {
        QUEUE_DATA_TYPE val = i;
        TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &val));
    }

    /* Pop first 6 elements */
    for (uint8_t i = 0U; i < 6U; i++)
    {
        TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
        TEST_ASSERT_EQUAL_UINT8(i, outValue);
    }

    /* Push 6 new elements wrapping rear past end of buffer */
    for (uint8_t i = 0U; i < 6U; i++)
    {
        QUEUE_DATA_TYPE val = (QUEUE_DATA_TYPE)(50U + i);
        TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &val));
    }

    TEST_ASSERT_TRUE(atomic_load(&q.rear) < atomic_load(&q.front));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.push(&q, &overflowVal));

    /* Remaining original elements (6..8) followed by 6 new ones (50..55) */
    for (uint8_t i = 6U; i < USABLE_CAPACITY; i++)
    {
        TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
        TEST_ASSERT_EQUAL_UINT8(i, outValue);
    }
    for (uint8_t i = 0U; i < 6U; i++)
    {
        TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
        TEST_ASSERT_EQUAL_UINT8((uint8_t)(50U + i), outValue);
    }
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));
}

void test_Queue_pushAndPop_ShouldWorkAcrossMultipleFillAndEmptyCycles(void)
{
    const QUEUE_DATA_TYPE overflowVal = 0xFFU;
    QUEUE_DATA_TYPE outValue = 0U;

    for (uint8_t cycle = 0U; cycle < 3U; cycle++)
    {
        for (uint8_t i = 0U; i < USABLE_CAPACITY; i++)
        {
            QUEUE_DATA_TYPE val = (QUEUE_DATA_TYPE)(cycle * 20U + i);
            TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &val));
        }
        TEST_ASSERT_EQUAL(QUEUE_ERROR, q.push(&q, &overflowVal));

        for (uint8_t i = 0U; i < USABLE_CAPACITY; i++)
        {
            TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
            TEST_ASSERT_EQUAL_UINT8((uint8_t)(cycle * 20U + i), outValue);
        }
        TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));
    }
}

void test_Queue_pushAndPop_ShouldReturnErrorAndNoOp_WhenNullOrUninitialized(void)
{
    Queue uninitQueue;
    memset(&uninitQueue, 0, sizeof(uninitQueue));
    uninitQueue.front = 2;
    uninitQueue.rear = 4;
    const QUEUE_DATA_TYPE inValue = 0x55U;
    QUEUE_DATA_TYPE outValue = 0x3CU;

    TEST_ASSERT_EQUAL(QUEUE_ERROR, Queue_push(NULL, &inValue));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, Queue_push(&uninitQueue, &inValue));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, Queue_pop(NULL, &outValue));
    TEST_ASSERT_EQUAL(QUEUE_ERROR, Queue_pop(&uninitQueue, &outValue));
    TEST_ASSERT_EQUAL_HEX8(0x3CU, outValue);
    TEST_ASSERT_EQUAL_INT32(2, atomic_load(&uninitQueue.front));
    TEST_ASSERT_EQUAL_INT32(4, atomic_load(&uninitQueue.rear));
}

void test_Queue_MultipleInstances_ShouldOperateIndependently(void)
{
    Queue q2;
    const QUEUE_DATA_TYPE v1 = 0x11U;
    const QUEUE_DATA_TYPE v2 = 0x22U;
    const QUEUE_DATA_TYPE v3 = 0x33U;
    QUEUE_DATA_TYPE outValue = 0U;

    TEST_ASSERT_EQUAL(QUEUE_OK, Queue_init(&q2));

    TEST_ASSERT_EQUAL(QUEUE_OK, q.push(&q, &v1));
    TEST_ASSERT_EQUAL(QUEUE_OK, q2.push(&q2, &v2));
    TEST_ASSERT_EQUAL(QUEUE_OK, q2.push(&q2, &v3));

    TEST_ASSERT_EQUAL(QUEUE_OK, q.pop(&q, &outValue));
    TEST_ASSERT_EQUAL_HEX8(0x11U, outValue);
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &outValue));

    TEST_ASSERT_EQUAL(QUEUE_OK, q2.pop(&q2, &outValue));
    TEST_ASSERT_EQUAL_HEX8(0x22U, outValue);
    TEST_ASSERT_EQUAL(QUEUE_OK, q2.pop(&q2, &outValue));
    TEST_ASSERT_EQUAL_HEX8(0x33U, outValue);
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q2.pop(&q2, &outValue));
}

/* 3. Single-Producer Single-Consumer (SPSC) multithreading stress test */

#define SPSC_TEST_ITEMS 100000U

typedef struct {
    Queue *queue;
    uint32_t count;
    uint32_t mismatchCount;
} SpscTestContext;

static void* spscProducerThread(void *arg)
{
    SpscTestContext *ctx = (SpscTestContext*)arg;
    for (uint32_t i = 0U; i < ctx->count; i++)
    {
        QUEUE_DATA_TYPE value = (QUEUE_DATA_TYPE)(i & 0xFFU);
        while (ctx->queue->push(ctx->queue, &value) != QUEUE_OK)
        {
            /* Spin until consumer frees a slot */
        }
    }
    return NULL;
}

static void* spscConsumerThread(void *arg)
{
    SpscTestContext *ctx = (SpscTestContext*)arg;
    for (uint32_t i = 0U; i < ctx->count; i++)
    {
        QUEUE_DATA_TYPE actual = 0U;
        while (ctx->queue->pop(ctx->queue, &actual) != QUEUE_OK)
        {
            /* Spin until producer pushes an item */
        }
        QUEUE_DATA_TYPE expected = (QUEUE_DATA_TYPE)(i & 0xFFU);
        if (actual != expected)
        {
            ctx->mismatchCount++;
        }
    }
    return NULL;
}

void test_Queue_SpscMultithreaded_ShouldTransferAllBytesInExactFifoOrder(void)
{
    SpscTestContext ctx = {
        .queue = &q,
        .count = SPSC_TEST_ITEMS,
        .mismatchCount = 0U
    };

    pthread_t producer;
    pthread_t consumer;
    QUEUE_DATA_TYPE leftover = 0U;

    TEST_ASSERT_EQUAL_INT(0, pthread_create(&producer, NULL, spscProducerThread, &ctx));
    TEST_ASSERT_EQUAL_INT(0, pthread_create(&consumer, NULL, spscConsumerThread, &ctx));

    TEST_ASSERT_EQUAL_INT(0, pthread_join(producer, NULL));
    TEST_ASSERT_EQUAL_INT(0, pthread_join(consumer, NULL));

    TEST_ASSERT_EQUAL_UINT32(0U, ctx.mismatchCount);
    TEST_ASSERT_EQUAL(QUEUE_ERROR, q.pop(&q, &leftover));
}
