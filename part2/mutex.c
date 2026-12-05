#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>

#include "mutex.h"

int get_thread_priority(pthread_t thread) {
    int policy;
    struct sched_param param;
    pthread_getschedparam(thread, &policy, &param);
    return param.sched_priority;
}

mutex_s* mutex_create() {
    mutex_s* m = (mutex_s*) malloc(sizeof(mutex_s));
    if (m == NULL) {
	    return NULL;
    }
    pthread_mutex_init(&(m->lock), NULL);
    pthread_cond_init(&(m->cv), NULL);
    // no owner on creation
    m->hasOwner = false;
    m->priority = 0;
    m->numWaiting = 0;
    return m;
}

int mutex_destroy(mutex_s* m) {
    // check that this mutex isn't owned by anyone
    if (m->numWaiting > 0 || m->hasOwner) {
        return 1;
    }
    pthread_mutex_destroy(&(m->lock));
    pthread_cond_destroy(&(m->cv));
    free(m);
    return 0;
}	

int mutex_lock(mutex_s* m) {
    pthread_mutex_lock(&(m->lock));
    if (!m->hasOwner) {
        m->ownerThread = pthread_self();
        m->hasOwner = true;
        m->priority = get_thread_priority(m->ownerThread);
    } else {
        if (pthread_equal(m->ownerThread, pthread_self())) {
            pthread_mutex_unlock(&m->lock);
            return 1;
        }
        int ownerPriority = get_thread_priority(m->ownerThread);
        int currPriority = get_thread_priority(pthread_self());
        // boost priority of thread w/mutex
        if (ownerPriority < currPriority) {
            pthread_setschedprio(m->ownerThread, currPriority);
        }
        // add the current thread to the array of waiting threads
        if (m->numWaiting < NUM_THREADS_WAITING) {
            (m->threadsWaiting)[m->numWaiting] = pthread_self();
            (m->numWaiting)++;
        } else {
            pthread_mutex_unlock(&m->lock);
            return 1;
        }
    }
    // ensure all other threads cannot access section,
    // bc they sleep for infinite time if they are not the mutex owner
    while (!pthread_equal(m->ownerThread, pthread_self())) {
        pthread_cond_wait(&(m->cv), &(m->lock));
    }
    pthread_mutex_unlock(&(m->lock));
    return 0;
}

int mutex_unlock(mutex_s* m) {
    pthread_mutex_lock(&(m->lock));
    // make sure the owner is unlocking mutex; otherwise, do nothing
    if (!m->hasOwner || !pthread_equal(pthread_self(), m->ownerThread)) {
        pthread_mutex_unlock(&(m->lock));
        return 1;
    }
    int priorityOriginal = m->priority;
    if (m->numWaiting > 0) {
        // find highest priority thread among those waiting
        int highestPriority = -30;
        int nextOwnerIndex = 0;
        pthread_t nextOwner;
        for (int i = 0; i < (m->numWaiting); i++) {
            int priority = get_thread_priority((m->threadsWaiting)[i]);
            if (priority > highestPriority) {
                highestPriority = priority;
                nextOwner = (m->threadsWaiting)[i];
                nextOwnerIndex = i;
            }
        }
        // make the highest priority thread the owner, remove from threadsWaiting
        for (int i = nextOwnerIndex; i < (m->numWaiting - 1); i++) {
            (m->threadsWaiting)[i] = (m->threadsWaiting)[i + 1];
        }
        (m->numWaiting)--;
        m->ownerThread = nextOwner;
        m->priority = get_thread_priority(nextOwner);
    } else {
        // if there are no threads waiting for mutex, just set ownerThread back to nothing
        m->hasOwner = false;
        m->priority = 0;
    }
    pthread_mutex_unlock(&(m->lock));
    // bump down the priority of the current thread to its original priority (bc mutex is unlocked)
    pthread_cond_broadcast(&(m->cv));
    if (pthread_setschedprio(pthread_self(), priorityOriginal) != 0) {
        return 1;
    }
    return 0;
}
