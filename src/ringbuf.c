#include "ringbuf.h"

void ringbuf_init(ringbuf_t *rb)
{
    rb->head = rb->tail = rb->dropped = 0;
}

uint32_t ringbuf_count(const ringbuf_t *rb)
{
    /* Free-running unsigned indices: the difference is correct across wraparound. */
    return rb->head - rb->tail;
}

bool ringbuf_put(ringbuf_t *rb, uint8_t byte)
{
    uint32_t head = rb->head;
    if (head - rb->tail >= RINGBUF_SIZE) {
        rb->dropped++;
        return false;
    }
    rb->data[head & (RINGBUF_SIZE - 1u)] = byte;
    rb->head = head + 1u;      /* publish only after the data byte is written */
    return true;
}

bool ringbuf_get(ringbuf_t *rb, uint8_t *byte)
{
    uint32_t tail = rb->tail;
    if (rb->head == tail)
        return false;
    *byte = rb->data[tail & (RINGBUF_SIZE - 1u)];
    rb->tail = tail + 1u;
    return true;
}
