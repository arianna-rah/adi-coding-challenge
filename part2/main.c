#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mutex.h"
 
#define PRIO_LOW   10
#define PRIO_MED   20
#define PRIO_HIGH  30
#define PRIO_MAIN  40   
 
#define LOW_TIME  100000000   // time low priority task spends w/ mutex locked (ns)
#define MED_TIME  200000000  // time spent in medium priority task (ns)
 
mutex_s* m;
static sem_t bin_sem;
static struct timespec start;
static double hp_wait;
 
static double ms_between(struct timespec a, struct timespec b) {
    return (b.tv_sec - a.tv_sec) * 1000.0 + (b.tv_nsec - a.tv_nsec) / 1e6;
}
 
static double elapsed_ms(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return ms_between(start, now);
}
 
// prints timestamp, which thread, and current priority
static void log_write(const char* thread, const char* msg) {
    int policy;
    struct sched_param sp;
    pthread_getschedparam(pthread_self(), &policy, &sp);
    printf("%.1f ms: %s (priority %d)  %s\n", elapsed_ms(), thread, sp.sched_priority, msg);
}

static void* lp_thread(void *arg) {
    mutex_lock(m);
    log_write("LOW", "has mutex");
    // give semaphore so main can begin high priority task
    sem_post(&bin_sem);
    
    // basically js count for LOW_TIME (100 ms)
    // print logs to show priority boost & that medium priority task doesn't pre-empt it
    for (int i = 0; i < LOW_TIME; i++) {
        if (i % 50000000 == 0) {
            log_write("LOW", "in critical section");
        }
    }
 
    log_write("LOW", "releasing mutex");
    mutex_unlock(m);
    log_write("LOW", "done");
    return NULL;
}
 
static void* mp_thread(void *arg) {
    log_write("MED", "started");
    // basically js count for 200 ms; it's MED_TIME * 2 because i found
    // an empty loop for MED_TIME only runs for ~100 ms
    for (volatile int i = 0; i < MED_TIME * 2; i++);
    log_write("MED", "done");
    return NULL;
}
 
static void* hp_thread(void *arg) {
    log_write("HIGH", "acquiring mutex");
    double requested = elapsed_ms();
    mutex_lock(m);
    hp_wait = elapsed_ms() - requested;
    log_write("HIGH", "acquired mutex");
    mutex_unlock(m);
    log_write("HIGH", "done");
    return NULL;
}
 
// creates a thread at the given priority
static int start_thread(pthread_t* t, void* (*func)(void*), int prio) {
    pthread_attr_t attr;
    struct sched_param sp = { .sched_priority = prio };
 
    // enable this program to have priority scheduling, not SCHED_OTHER
    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    pthread_attr_setschedparam(&attr, &sp);
 
    int threadCreated = pthread_create(t, &attr, func, NULL);
    pthread_attr_destroy(&attr);
    if (threadCreated != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(threadCreated));
    }
    return threadCreated;
}
 
int main(int argc, char **argv) {
 
    // pinning to one core because there was odd behavior when I didn't:
    // even though low priority would be boosted & high priority task would take mutex,
    // low would finish before medium & high task
    cpu_set_t cpus;
    CPU_ZERO(&cpus);
    CPU_SET(0, &cpus);

    if (sched_setaffinity(0, sizeof(cpus), &cpus) != 0) {
        perror("sched_setaffinity");
        return 1;
    }
 
    // set the main task to be highest priority
    struct sched_param sp;
    sp.sched_priority = PRIO_MAIN;
    int err = pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
    if (err != 0) {
        fprintf(stderr, "Can't use SCHED_FIFO (%s).\n", strerror(err));
        return 1;
    }
 
    m = mutex_create();
    if (m == NULL) {
        fprintf(stderr, "mutex_create failed\n");
        return 1;
    }
    sem_init(&bin_sem, 0, 0);

    clock_gettime(CLOCK_MONOTONIC, &start);
 
    pthread_t low, med, high;
    if (start_thread(&low, lp_thread, PRIO_LOW) != 0) {
        return 1;
    }
    
    // only start high priority task after low priority has started (and given semaphore)
    sem_wait(&bin_sem);
    if (start_thread(&high, hp_thread, PRIO_HIGH) != 0) {
        return 1;
    }
    if (start_thread(&med, mp_thread, PRIO_MED) != 0) {
        return 1;
    }
    pthread_join(low, NULL);
    pthread_join(med, NULL);
    pthread_join(high, NULL);
 
    printf("\nHIGH waited %.1f ms for the mutex\n", hp_wait);
 
    mutex_destroy(m);
    sem_destroy(&bin_sem);
    return 0;
}