#include "ring_buffer.h"

bool ringbuf_init(ringbuf_t *rb, uint8_t *storage, size_t capacity) {
    // only make a ring buffer if it's capacity is in range and a power of 2
    if (capacity < 2 || capacity > 65536 || capacity & (capacity - 1)) {
        return false;
    }
    rb->backing_array = storage;
    rb->capacity = capacity;
    rb->head = 0;
    rb->tail = 0;
    return true;
}

bool ringbuf_push(ringbuf_t* rb, uint8_t byte) {
    uint16_t head_copy = rb->head;
    uint16_t tail_copy = rb->tail;
    if (((tail_copy + 1) & (rb->capacity - 1)) == head_copy) {
        return false;
    }
    (rb->backing_array)[tail_copy] = byte;
    // when accessing tail, you see the new data written/tail index after push() done
    atomic_store_explicit(&rb->tail, (tail_copy + 1) & (rb->capacity - 1), memory_order_release);
    return true;
}

bool ringbuf_pop(ringbuf_t* rb, uint8_t* out) {
    uint16_t head_copy = rb->head;
    uint16_t tail_copy = rb->tail;
    if (tail_copy == head_copy) {
	    return false;
    }
    // don't need to clear backing array at head, just place value in dummy pointer
    *out = (rb->backing_array)[head_copy];
    atomic_store_explicit(&rb->head, (head_copy + 1) & (rb->capacity - 1), memory_order_release);
    return true;
} 
    
size_t ringbuf_get_used(const ringbuf_t* rb) {
    uint16_t head_copy = rb->head;
    uint16_t tail_copy = rb->tail;
    return ((tail_copy + rb->capacity) - head_copy) & (rb->capacity - 1);
}    

size_t ringbuf_get_free(const ringbuf_t* rb) {
    uint16_t head_copy = rb->head;
    uint16_t tail_copy = rb->tail;
    return ((head_copy + rb->capacity) - tail_copy - 1) & (rb->capacity - 1);
}    