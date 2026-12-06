/*
 * Lock-free single-producer / single-consumer byte ring buffer.
 * Producer: USART1 RX interrupt. Consumer: main loop. No interrupt masking needed
 * because head is written only by the producer and tail only by the consumer, and
 * 32-bit aligned loads/stores are atomic on Cortex-M.
 *
 * Portable C (no hardware access): unit-tested on the host, see tests/host/.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define RINGBUF_SIZE 64u   /* must be a power of two */
_Static_assert((RINGBUF_SIZE & (RINGBUF_SIZE - 1u)) == 0, "RINGBUF_SIZE must be a power of two");

typedef struct {
    volatile uint32_t head;    /* next write index (free-running) */
    volatile uint32_t tail;    /* next read index  (free-running) */
    volatile uint32_t dropped; /* bytes lost because the buffer was full */
    uint8_t data[RINGBUF_SIZE];
} ringbuf_t;

void     ringbuf_init(ringbuf_t *rb);
bool     ringbuf_put(ringbuf_t *rb, uint8_t byte);   /* false (and dropped++) if full */
bool     ringbuf_get(ringbuf_t *rb, uint8_t *byte);  /* false if empty */
uint32_t ringbuf_count(const ringbuf_t *rb);
