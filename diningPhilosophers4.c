#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#include "common.h"
#include "common_threads.h"
#include "zemaphore.h"

#define MAX_PHILOSOPHERS 20

Zem_t forks[MAX_PHILOSOPHERS];
Zem_t mutex;

int fork_available[MAX_PHILOSOPHERS];
int eat_count[MAX_PHILOSOPHERS];

int N;

// Track when a fork is picked up
void pick_up_fork(int fork_id) {
    Zem_wait(&forks[fork_id]);

    Zem_wait(&mutex);
    fork_available[fork_id] = 0;
    Zem_post(&mutex);
}

// Release a fork
void put_down_fork(int fork_id) {
    Zem_wait(&mutex);
    fork_available[fork_id] = 1;
    Zem_post(&forks[fork_id]);
    Zem_post(&mutex);
}

// Rogue philosopher searches for any available second fork
int pick_any_fork(int first_fork) {
    while (1) {
        Zem_wait(&mutex);

        for (int i = 0; i < N; i++) {
            if (i != first_fork && fork_available[i]) {
                fork_available[i] = 0;
                Zem_wait(&forks[i]);
                Zem_post(&mutex);
                return i;
            }
        }

        Zem_post(&mutex);
        usleep(10000);
    }
}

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

        // Everyone picks up their left fork first
        pick_up_fork(left);

        printf("Philosopher %d picked up left fork %d\n",
               id, left);

        sleep(1);

        int second_fork;

        if (id == 0) {
            // Rogue philosopher can take any available fork
            second_fork = pick_any_fork(left);

            printf("Rogue philosopher %d picked up fork %d\n",
                   id, second_fork);
        } else {
            // Regular philosophers wait for their right fork
            second_fork = right;
            pick_up_fork(second_fork);

            printf("Philosopher %d picked up right fork %d\n",
                   id, second_fork);
        }

        printf("Philosopher %d is eating\n", id);
        sleep(1);

        eat_count[id]++;

        put_down_fork(second_fork);
        put_down_fork(left);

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

    if (N < 3 || N > MAX_PHILOSOPHERS) {
        printf("Number of philosophers must be between 3 and 20.\n");
        return 1;
    }

    pthread_t threads[MAX_PHILOSOPHERS];
    int ids[MAX_PHILOSOPHERS];

    Zem_init(&mutex, 1);

    for (int i = 0; i < N; i++) {
        Zem_init(&forks[i], 1);
        fork_available[i] = 1;
        eat_count[i] = 0;
    }

    for (int i = 0; i < N; i++) {
        ids[i] = i;
        Pthread_create(&threads[i], NULL,
                       philosopher, &ids[i]);
    }

    for (int i = 0; i < N; i++) {
        Pthread_join(threads[i], NULL);
    }

    return 0;
}