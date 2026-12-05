#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdbool.h>

typedef struct { 
    uint8_t* backing_array;
    _Atomic uint16_t head;
    _Atomic uint16_t tail;
    _Atomic size_t capacity;
 } ringbuf_t;

bool   ringbuf_init(ringbuf_t *rb, uint8_t *storage, size_t capacity);
bool   ringbuf_push(ringbuf_t *rb, uint8_t byte);   /* producer only */
bool   ringbuf_pop(ringbuf_t *rb, uint8_t *out);    /* consumer only */
size_t ringbuf_get_used(const ringbuf_t *rb);
size_t ringbuf_get_free(const ringbuf_t *rb);
