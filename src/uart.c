/* The worker. Stores bytes and puts messages together from them. */

#include "uart.h"

#include <string.h>

/* Empties the waiting line. */
void rb_init(ring_t *rb) { memset(rb, 0, sizeof *rb); }

/* Puts one byte at the end of the line. */
int rb_push(ring_t *rb, uint8_t byte)
{
    if (rb->count == RB_SIZE) return -1;
    rb->data[rb->head] = byte;
    rb->head = (rb->head + 1) % RB_SIZE;
    rb->count++;
    return 0;
}

/* Takes the oldest byte from the front. */
int rb_pop(ring_t *rb, uint8_t *byte)
{
    if (rb->count == 0) return -1;
    *byte = rb->data[rb->tail];
    rb->tail = (rb->tail + 1) % RB_SIZE;
    rb->count--;
    return 0;
}

/* What the reader is waiting for. */
enum { WAIT_START, WAIT_LENGTH, WAIT_PAYLOAD, WAIT_CHECKSUM };

/* Makes the reader forget everything. */
void parser_init(parser_t *p) { memset(p, 0, sizeof *p); }

/* Gets one byte at a time and shouts when a full message is ready. */
parse_result_t parser_feed(parser_t *p, uint8_t byte)
{
    switch (p->state) {
    case WAIT_START:
        if (byte == FRAME_START) p->state = WAIT_LENGTH;
        return P_MORE;

    case WAIT_LENGTH:
        if (byte == 0 || byte > MAX_PAYLOAD) {
            p->state = WAIT_START;
            return P_ERROR;
        }
        p->len = byte;
        p->sum = byte;
        p->pos = 0;
        p->state = WAIT_PAYLOAD;
        return P_MORE;

    case WAIT_PAYLOAD:
        p->payload[p->pos++] = byte;
        p->sum = (uint8_t)(p->sum + byte);
        if (p->pos == p->len) p->state = WAIT_CHECKSUM;
        return P_MORE;

    default: /* WAIT_CHECKSUM */
        p->state = WAIT_START;
        return byte == p->sum ? P_FRAME : P_ERROR;
    }
}
