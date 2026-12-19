# UART frame parser

C

Finds messages in a noisy stream of bytes, checks them and throws out the broken ones. The parser has no `malloc` and no Linux calls, so the same `uart.c` can run on a microcontroller.

    $ make
    $ ./build/app data/capture.bin
    message (7 bytes): temp=21
    message (8 bytes): speed=40
    message (7 bytes): temp=22
    message (3 bytes): \x01\xAA\x02
    4 good, 2 broken

## Frame
    0xAA | LENGTH | PAYLOAD | CHECKSUM

- Length: 1 to 32 bytes.
- Checksum: length plus all payload bytes, lowest 8 bits.

`0xAA` can also appear inside the payload. After a broken frame the parser looks for the next start byte. If a broken length swallows the start of the next frame, that one is lost too, and the parser finds its way again after it.

## Parts
- **Ring buffer**: on a microcontroller the interrupt puts bytes in and the main loop takes them out. Here both run in one thread.
- **Parser**: a small state machine that gets one byte at a time.

If you push from an interrupt, turn interrupts off around `rb_pop`, because both sides change `count`.

## Read from a real port
    stty -F /dev/ttyUSB0 115200 raw
    ./build/app /dev/ttyUSB0

## Tests
    make test

## About
Built with AI help. I'm using it to learn and extend it.

Licence: [MIT](LICENSE)
