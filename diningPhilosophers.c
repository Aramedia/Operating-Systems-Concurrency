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

int N;

void *philosopher(void *arg) {

    int id = *(int *)arg;

    int left = id;
    int right = (id + 1) % N;

    while (1) {

        // Philosopher thinks
        printf("Philosopher %d is thinking\n", id);
        sleep(2);

        // Pick up left fork
        Zem_wait(&forks[left]);

        printf("Philosopher %d picked up left fork %d\n",
               id, left);

        // Give another philosopher a chance to run
        sleep(1);

        // Pick up right fork
        Zem_wait(&forks[right]);

        printf("Philosopher %d picked up right fork %d\n",
               id, right);

        // Eat
        printf("Philosopher %d is eating\n", id);
        sleep(1);

        // Put down both forks
        Zem_post(&forks[left]);
        Zem_post(&forks[right]);

        printf("Philosopher %d finished eating\n", id);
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

    // Initialize each fork semaphore
    for (int i = 0; i < N; i++) {
        Zem_init(&forks[i], 1);
    }

    // Create philosopher threads
    for (int i = 0; i < N; i++) {

        ids[i] = i;

        Pthread_create(&threads[i], NULL,
                       philosopher, &ids[i]);
    }

    // Wait for philosopher threads
    for (int i = 0; i < N; i++) {
        Pthread_join(threads[i], NULL);
    }

    return 0;
}

