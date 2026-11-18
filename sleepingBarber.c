#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#include "common.h"
#include "common_threads.h"
#include "zemaphore.h"

#define MAX_CUSTOMERS 100

int chairs;
int waiting = 0;
int total_customers;
int shop_closed = 0;

int queue[MAX_CUSTOMERS];
int front = 0;
int rear = 0;

Zem_t customers;
Zem_t mutex;
Zem_t haircut_done[MAX_CUSTOMERS];

void *barber(void *arg) {
    (void)arg;

    while (1) {
        printf("Barber is sleeping, waiting for customers...\n");

        // Sleep until a customer arrives
        Zem_wait(&customers);

        Zem_wait(&mutex);

        // Check whether the shop is closed
        if (shop_closed && waiting == 0) {
            Zem_post(&mutex);
            printf("Barber is going home.\n");
            break;
        }

        // Get the next customer from the queue
        int customer_id = queue[front];
        front = (front + 1) % MAX_CUSTOMERS;

        waiting--;

        Zem_post(&mutex);

        printf("Barber starts cutting customer %d's hair\n",
               customer_id);

        sleep(2);

        printf("Barber finished cutting customer %d's hair\n",
               customer_id);

        // Tell this specific customer their haircut is finished
        Zem_post(&haircut_done[customer_id]);
    }

    return NULL;
}

void *customer(void *arg) {
    int id = *(int *)arg;

    printf("Customer %d arrives at the barbershop\n", id);

    Zem_wait(&mutex);

    if (waiting >= chairs) {
        printf("Customer %d leaves (no available chairs)\n", id);

        Zem_post(&mutex);
        return NULL;
    }

    // Customer takes an available waiting chair
    waiting++;

    queue[rear] = id;
    rear = (rear + 1) % MAX_CUSTOMERS;

    printf("Customer %d sits in waiting room (%d/%d chairs occupied)\n",
           id, waiting, chairs);

    Zem_post(&mutex);

    // Wake the barber if sleeping
    Zem_post(&customers);

    // Wait until the barber finishes the haircut
    Zem_wait(&haircut_done[id]);

    printf("Customer %d leaves after haircut\n", id);

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <number of waiting chairs>\n", argv[0]);
        return 1;
    }

    chairs = atoi(argv[1]);

    if (chairs < 1 || chairs > 20) {
        printf("Number of chairs must be between 1 and 20.\n");
        return 1;
    }

    total_customers = chairs + 5;

    pthread_t barber_thread;
    pthread_t customer_threads[MAX_CUSTOMERS];

    int customer_ids[MAX_CUSTOMERS];

    Zem_init(&customers, 0);
    Zem_init(&mutex, 1);

    for (int i = 0; i < total_customers; i++) {
        Zem_init(&haircut_done[i], 0);
    }

    printf("Barbershop opened with %d waiting chairs and %d customers.\n",
           chairs, total_customers);

    // Start the barber
    Pthread_create(&barber_thread, NULL, barber, NULL);

    // Create customer threads
    for (int i = 0; i < total_customers; i++) {
        customer_ids[i] = i;

        Pthread_create(&customer_threads[i], NULL,
                       customer, &customer_ids[i]);

        // Customers arrive at slightly different times
        usleep(200000);
    }

    // Wait for all customer threads to finish
    for (int i = 0; i < total_customers; i++) {
        Pthread_join(customer_threads[i], NULL);
    }

    printf("\nAll customers have been handled. Barbershop closing.\n");

    // Mark the shop as closed
    Zem_wait(&mutex);
    shop_closed = 1;
    Zem_post(&mutex);

    // Wake the barber so it can exit
    Zem_post(&customers);

    // Wait for the barber to finish
    Pthread_join(barber_thread, NULL);

    printf("Barber has gone home. Shop closed.\n");

    return 0;
}