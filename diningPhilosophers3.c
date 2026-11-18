#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#include "common.h"
#include "common_threads.h"
#include "zemaphore.h"

#define MAX_PHILOSOPHERS 20

Zem_t forks[MAX_PHILOSOPHERS];
Zem_t table;

int N;
int eat_count[MAX_PHILOSOPHERS];

void *philosopher(void *arg) {

    int id = *(int *)arg;

    int left = id;
    int right = (id + 1) % N;

    while (1) {

        // Think away from the table
        printf("Philosopher %d is thinking\n", id);

        if (id == 0) {
            sleep(3);
        } else {
            sleep(0);
        }

        printf("Philosopher %d is hungry\n", id);

        // Wait for an available seat
        Zem_wait(&table);

        printf("Philosopher %d sat at the table\n", id);

        // Pick up right fork first
        Zem_wait(&forks[right]);

        printf("Philosopher %d picked up right fork %d\n",
               id, right);

        // Give other threads a chance to run
        sleep(1);

        // Pick up left fork
        Zem_wait(&forks[left]);

        printf("Philosopher %d picked up left fork %d\n",
               id, left);

        // Eat
        printf("Philosopher %d is eating\n", id);

        sleep(1);

        eat_count[id]++;

        // Release both forks
        Zem_post(&forks[right]);
        Zem_post(&forks[left]);

        printf("Philosopher %d finished eating (%d times)\n",
               id, eat_count[id]);

        // Leave the table
        Zem_post(&table);

        printf("Philosopher %d left the table\n", id);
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

    // Allow only N-1 philosophers at the table
    Zem_init(&table, N - 1);

    // Initialize each fork
    for (int i = 0; i < N; i++) {

        Zem_init(&forks[i], 1);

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