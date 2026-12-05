## Part 1: SPSC Ring Buffer

### Background
A fixed-capacity Single-Producer Single-Consumer (SPSC) ring buffer is a first-in first-out circular data structure which can only store a given number of elements. It only lets one thread, or interrupt service routine, write to the buffer (producer), and one read from the buffer (consumer) at a time.

### Implementation
My implementation of an SPSC ring buffer receives a pointer to an array and a fixed capacity value, and initializes a struct with a pointer to the backing array, the current index to write at (tail), the index to read at (head), and a capacity value. The buffer capacity must be a power of two for the buffer, because I used a bitwise AND (& (capacity - 1)) to find the index of the head/tail when a "wraparound" occurs. 

To ensure the buffer is ISR-safe, the head, tail, and capacity attributes are atomic. On each push, after checking whether the buffer is full, only the tail is incremented (adding to back), and on each pop (after checking whether the buffer is empty), only the head is incremented (removing from front). This ensures that even if an interrupt pushes to the buffer while another thread is popping, the data will still be removed in the right place (the head variable will still be accurate). For push and pop operations, I also use atomic_store_explicit() with memory_order_release when updating the read/write index so that the other thread only sees the data writes/reads after they've been completed (ex: producer thread sees the freed space after pop() is completed).

### Limitations
As part of this structure, there are a couple things that could still present issues:
    - The final ring buffer uses one less byte of storage than its capacity, because of the way I check the buffer is full. I check whether the index after tail is head to show the array is full; however, this will flag even if the slot at tail is empty, so there is 1 less byte of usable capacity.
    - The values returned by ringbuf_get_free() and ringbuf_get_used() could be wrong, as an interrupt could trigger in the middle of reading those values, incrementing the true value of head after the previous value had been saved/read. In that case, the functions return a value for free/used bytes that is one more/less than the true value (and this can be off by more than one as well, if multiple pushes/pops are called between reading the head and tail).