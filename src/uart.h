/* The map of the project: a waiting line for bytes, and a reader that finds messages in them. */

#ifndef UART_H
#define UART_H
#include <stdint.h>

#define RB_SIZE     16
#define FRAME_START 0xAA
#define MAX_PAYLOAD 32

/* The waiting line. Bytes go in at one end and come out at the other. */
typedef struct {
    uint8_t  data[RB_SIZE];
    unsigned head, tail, count;
} ring_t;

void rb_init(ring_t *rb);
int  rb_push(ring_t *rb, uint8_t byte);  /* 0, or -1 if full  */
int  rb_pop(ring_t *rb, uint8_t *byte);  /* 0, or -1 if empty */

/* What the reader remembers between two bytes. */
typedef struct {
    int     state;
    uint8_t len;
    uint8_t pos;
    uint8_t sum;
    uint8_t payload[MAX_PAYLOAD];
} parser_t;

typedef enum { P_MORE = 0, P_FRAME = 1, P_ERROR = -1 } parse_result_t;

void parser_init(parser_t *p);

/* P_FRAME: p->payload and p->len hold a checked message.
 * P_ERROR: bad length or checksum. The parser is ready for a new frame.
 * P_MORE:  anything else, including noise between frames. */
parse_result_t parser_feed(parser_t *p, uint8_t byte);

#endif
