/* Reads raw bytes from a file or a serial port and prints the messages it finds. */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "uart.h"

/* Prints a message. Strange bytes are shown as numbers. */
static void print_message(const parser_t *p)
{
    printf("message (%d bytes): ", p->len);
    for (int i = 0; i < p->len; i++) {
        if (isprint(p->payload[i])) putchar(p->payload[i]);
        else printf("\\x%02X", p->payload[i]);
    }
    putchar('\n');
    fflush(stdout);
}

/* Takes everything out of the waiting line and gives it to the reader. */
static void drain(ring_t *rb, parser_t *p, int *good, int *bad)
{
    uint8_t byte;
    while (rb_pop(rb, &byte) == 0) {
        parse_result_t r = parser_feed(p, byte);
        if (r == P_FRAME) {
            print_message(p);
            (*good)++;
        } else if (r == P_ERROR) {
            (*bad)++;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s FILE\nUse - to read from a pipe.\n", argv[0]);
        return 2;
    }
    int fd = strcmp(argv[1], "-") == 0 ? STDIN_FILENO : open(argv[1], O_RDONLY | O_NOCTTY);
    if (fd < 0) {
        perror(argv[1]);
        return 1;
    }

    ring_t rb;
    parser_t p;
    int good = 0, bad = 0;
    rb_init(&rb);
    parser_init(&p);

    for (;;) {
        uint8_t chunk[RB_SIZE];
        ssize_t n = read(fd, chunk, sizeof chunk);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) {
            perror(argv[1]);
            return 1;
        }
        if (n == 0) break;
        for (ssize_t i = 0; i < n; i++) rb_push(&rb, chunk[i]);
        drain(&rb, &p, &good, &bad);
    }
    printf("%d good, %d broken\n", good, bad);
    return 0;
}
