#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>

#include "common.h"
#include "common_threads.h"
#include "zemaphore.h"

#define MAX_PHILOSOPHERS 20

Zem_t forks[MAX_PHILOSOPHERS];
Zem_t mutex;

int fork_available[MAX_PHILOSOPHERS];
int eat_count[MAX_PHILOSOPHERS];

int N;

// Check whether both forks are available
int pick_up_forks(int left, int right) {

    Zem_wait(&mutex);

    if (fork_available[left] && fork_available[right]) {

        fork_available[left] = 0;
        fork_available[right] = 0;

        Zem_post(&mutex);

        Zem_wait(&forks[left]);
        Zem_wait(&forks[right]);

        return 1;
    }

    Zem_post(&mutex);

    return 0;
}

// Put down both forks
void put_down_forks(int left, int right) {

    Zem_wait(&mutex);

    Zem_post(&forks[left]);
    Zem_post(&forks[right]);

    fork_available[left] = 1;
    fork_available[right] = 1;

    Zem_post(&mutex);
}

// Philosopher thread
void *philosopher(void *arg) {

    int id = *(int *)arg;

    int left = id;
    int right = (id + 1) % N;

    while (1) {

        printf("Philosopher %d is thinking\n", id);

        if (id == 0) {
            sleep(3);
        } else {
            sleep(0);
        }

        printf("Philosopher %d is hungry\n", id);

        // Wait until both forks are available
        while (!pick_up_forks(left, right)) {
            usleep(10000);
        }

        printf("Philosopher %d picked up both forks\n", id);

        // Eat
        printf("Philosopher %d is eating\n", id);

        eat_count[id]++;

        sleep(1);

        // Release forks
        put_down_forks(left, right);

        printf("Philosopher %d finished eating (%d times)\n",
               id, eat_count[id]);
    }

    return NULL;
}

int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Usage: %s <number of philosophers>\n", argv[0]);
        return 1;
    }

    N = atoi(argv[1]);

    if (N < 3 || N > 20) {
        printf("Number of philosophers must be between 3 and 20.\n");
        return 1;
    }

    pthread_t threads[MAX_PHILOSOPHERS];
    int ids[MAX_PHILOSOPHERS];

    Zem_init(&mutex, 1);

    // Initialize forks
    for (int i = 0; i < N; i++) {

        Zem_init(&forks[i], 1);

        fork_available[i] = 1;
        eat_count[i] = 0;
    }

    // Create philosopher threads
    for (int i = 0; i < N; i++) {

        ids[i] = i;

        Pthread_create(&threads[i], NULL,
                       philosopher, &ids[i]);
    }

    // Wait for threads
    for (int i = 0; i < N; i++) {
        Pthread_join(threads[i], NULL);
    }

    return 0;
}