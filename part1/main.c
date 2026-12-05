#include <stdio.h>
#include "ring_buffer.h"

#define CAPACITY 8

static void print_status(const ringbuf_t *rb) {
    printf("  used = %zu, free = %zu\n", ringbuf_get_used(rb), ringbuf_get_free(rb));
}

// Pushes and pops bytes into a ring buffer.
// The print statements are the outputs. They show what is in the buffer, what is used and free, 
// and the order that items come out from the buffer in.
int main(void) {
    uint8_t storage[CAPACITY];
    ringbuf_t rb;
    uint8_t byte;

    if (!ringbuf_init(&rb, storage, CAPACITY)) {
        printf("could not make ringbuf\n");
        return 1;
    }
    printf("made ring buf with capacity %d\n", CAPACITY);

    if (ringbuf_pop(&rb, &byte)) {
        printf("\npop failed: popped from empty buffer\n");
    }

    for (uint8_t i = 1; i <= CAPACITY; i++) {
        if (ringbuf_push(&rb, i * 10)) {
            printf("pushed %u\n", i * 10);
        } else {
            printf("push %u failed\n", i * 10);
        }
    }
    print_status(&rb);

    printf("Popping 4 items:\n");
    for (int i = 0; i < 4; i++) {
        if (ringbuf_pop(&rb, &byte)) {
            printf("popped %u\n", byte);
        }
    }
    print_status(&rb);

    printf("\nPushing again:\n");
    for (uint8_t v = 50; v < 52; v++) {
        if (ringbuf_push(&rb, v)) {
            printf("pushed %u\n", v);
        }
    }
    print_status(&rb);

    printf("\nPop all:\n");
    while (ringbuf_pop(&rb, &byte)) {
        printf("popped %u\n", byte);
    }
    print_status(&rb);

    return 0;
}
