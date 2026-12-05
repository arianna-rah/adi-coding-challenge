#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>

#ifndef MUTEX_H_
#define MUTEX_H_

#define NUM_THREADS_WAITING 10

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t cv;
    pthread_t ownerThread;
    bool hasOwner;
    int priority;
    pthread_t threadsWaiting[NUM_THREADS_WAITING];
    int numWaiting;
} mutex_s;

int get_thread_priority(pthread_t thread);
mutex_s* mutex_create();
int mutex_destroy(mutex_s* m);
int mutex_lock(mutex_s* m);
int mutex_unlock(mutex_s* m);

#endif // MUTEX_H_