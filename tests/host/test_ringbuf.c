#include <stdint.h>
#include "ringbuf.h"
#include "unity_lite.h"

static void test_empty(void)
{
    ringbuf_t rb;
    uint8_t b;
    ringbuf_init(&rb);
    CHECK_EQ(ringbuf_count(&rb), 0u);
    CHECK(!ringbuf_get(&rb, &b));
}

static void test_fifo_order(void)
{
    ringbuf_t rb;
    uint8_t b;
    ringbuf_init(&rb);
    for (uint8_t i = 0; i < 10; i++) CHECK(ringbuf_put(&rb, i));
    CHECK_EQ(ringbuf_count(&rb), 10u);
    for (uint8_t i = 0; i < 10; i++) {
        CHECK(ringbuf_get(&rb, &b));
        CHECK_EQ(b, i);
    }
    CHECK(!ringbuf_get(&rb, &b));
}

static void test_full_drops(void)
{
    ringbuf_t rb;
    uint8_t b;
    ringbuf_init(&rb);
    for (unsigned i = 0; i < RINGBUF_SIZE; i++) CHECK(ringbuf_put(&rb, (uint8_t)i));
    CHECK(!ringbuf_put(&rb, 0xAA));         /* full: rejected, counted */
    CHECK(!ringbuf_put(&rb, 0xBB));
    CHECK_EQ(rb.dropped, 2u);
    CHECK_EQ(ringbuf_count(&rb), RINGBUF_SIZE);
    CHECK(ringbuf_get(&rb, &b));
    CHECK_EQ(b, 0);                         /* oldest data kept, newest dropped */
    CHECK(ringbuf_put(&rb, 0xCC));          /* room again */
}

static void test_index_wraparound(void)
{
    /* Start the free-running indices just below UINT32_MAX to cover overflow. */
    ringbuf_t rb;
    uint8_t b;
    ringbuf_init(&rb);
    rb.head = rb.tail = 0xFFFFFFF0u;
    for (unsigned round = 0; round < 3; round++) {
        for (unsigned i = 0; i < 40; i++) CHECK(ringbuf_put(&rb, (uint8_t)(i + round)));
        CHECK_EQ(ringbuf_count(&rb), 40u);
        for (unsigned i = 0; i < 40; i++) {
            CHECK(ringbuf_get(&rb, &b));
            CHECK_EQ(b, (uint8_t)(i + round));
        }
    }
    CHECK_EQ(ringbuf_count(&rb), 0u);
    CHECK_EQ(rb.dropped, 0u);
}

int main(void)
{
    RUN(test_empty);
    RUN(test_fifo_order);
    RUN(test_full_drops);
    RUN(test_index_wraparound);
    TEST_MAIN_END();
}
