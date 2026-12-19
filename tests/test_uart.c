/* The examiner. Sends good, broken and noisy bytes. */

#include <string.h>
#include "test.h"
#include "uart.h"

/* First in, first out. Full means full. */
static void order_and_limits(void)
{
    ring_t rb;
    uint8_t b = 0;
    rb_init(&rb);
    CHECK(rb_pop(&rb, &b) == -1);
    for (int i = 0; i < RB_SIZE; i++) CHECK(rb_push(&rb, (uint8_t)i) == 0);
    CHECK(rb_push(&rb, 99) == -1);
    for (int i = 0; i < RB_SIZE; i++) { CHECK(rb_pop(&rb, &b) == 0); CHECK(b == i); }
    CHECK(rb_pop(&rb, &b) == -1);
}

/* Runs in circles a thousand times without losing a byte. */
static void wraps_around(void)
{
    ring_t rb;
    uint8_t b = 0;
    int bad = 0;
    rb_init(&rb);
    for (int i = 0; i < 1000; i++) {
        bad += rb_push(&rb, (uint8_t)i) != 0;
        bad += rb_push(&rb, (uint8_t)(i + 1)) != 0;
        bad += rb_pop(&rb, &b) != 0 || b != (uint8_t)i;
        bad += rb_pop(&rb, &b) != 0 || b != (uint8_t)(i + 1);
    }
    CHECK(bad == 0);
}

/* Helper: sends many bytes and counts messages and errors. */
static parse_result_t send(parser_t *p, const uint8_t *d, size_t n, int *frames, int *errors)
{
    parse_result_t last = P_MORE;
    for (size_t i = 0; i < n; i++) {
        last = parser_feed(p, d[i]);
        *frames += last == P_FRAME;
        *errors += last == P_ERROR;
    }
    return last;
}
#define SEND(...) do { const uint8_t d[] = {__VA_ARGS__}; last = send(&p, d, sizeof d, &frames, &errors); } while (0)
#define SETUP parser_t p; int frames = 0, errors = 0; parse_result_t last; parser_init(&p)

/* One clean message must be found. */
static void good_frame(void)
{
    SETUP;
    SEND(0xAA, 3, 1, 2, 3, 9);
    CHECK(last == P_FRAME);
    CHECK(frames == 1 && errors == 0);
    CHECK(p.len == 3 && p.payload[0] == 1 && p.payload[2] == 3);
}

/* The start byte can also be normal data. */
static void start_byte_in_payload(void)
{
    SETUP;
    SEND(0xAA, 2, 0xAA, 0xAA, 0x56); /* 2 + 0xAA + 0xAA = 0x156 */
    CHECK(last == P_FRAME);
    CHECK(p.len == 2 && p.payload[1] == 0xAA);
}

/* The biggest allowed message must fit. */
static void longest_frame(void)
{
    SETUP;
    uint8_t d[MAX_PAYLOAD + 3] = {0xAA, MAX_PAYLOAD};
    memset(d + 2, 1, MAX_PAYLOAD);
    d[MAX_PAYLOAD + 2] = MAX_PAYLOAD * 2;
    last = send(&p, d, sizeof d, &frames, &errors);
    CHECK(last == P_FRAME && errors == 0);
}

/* Rubbish before a message is ignored. */
static void noise_is_ignored(void)
{
    SETUP;
    SEND(0x00, 0x13, 0xFF, 0xAA, 1, 7, 8);
    CHECK(last == P_FRAME && errors == 0);
}

/* After broken messages, the next good one still works. */
static void recovers(void)
{
    SETUP;
    SEND(0xAA, 1, 7, 99); /* wrong checksum */
    CHECK(last == P_ERROR);
    SEND(0xAA, 0);
    CHECK(last == P_ERROR);
    SEND(0xAA, MAX_PAYLOAD + 1);
    CHECK(last == P_ERROR);
    SEND(0xAA, 1, 7, 8);
    CHECK(last == P_FRAME);
    CHECK(frames == 1 && errors == 3);
}

/* Runs all the checks. */
int main(void)
{
    RUN(order_and_limits);
    RUN(wraps_around);
    RUN(good_frame);
    RUN(start_byte_in_payload);
    RUN(longest_frame);
    RUN(noise_is_ignored);
    RUN(recovers);
    return REPORT();
}
