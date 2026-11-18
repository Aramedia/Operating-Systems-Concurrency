#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#include "common.h"
#include "common_threads.h"
#include "zemaphore.h"

#define MAX_CUSTOMERS 100
#define MAX_BARBERS 10

int chairs;
int num_barbers;
int total_customers;

int waiting = 0;
int shop_closed = 0;
int queue[MAX_CUSTOMERS];
int front = 0;
int rear = 0;

Zem_t customers;
Zem_t mutex;
Zem_t haircut_done[MAX_CUSTOMERS];

void *barber(void *arg) {
    int id = *(int *)arg;

    while (1) {

        printf("Barber %d is waiting for customers...\n", id);

        // Wait until a customer is available
        Zem_wait(&customers);

        Zem_wait(&mutex);

        // Stop the barber when the shop closes
        if (shop_closed && waiting == 0) {
            Zem_post(&mutex);
            printf("Barber %d is going home.\n", id);
            break;
        }       

        // Get the next customer
        int customer_id = queue[front];
        front = (front + 1) % MAX_CUSTOMERS;

        waiting--;

        Zem_post(&mutex);

        printf("Barber %d starts cutting customer %d's hair\n",
               id, customer_id);

        sleep(2);

        printf("Barber %d finished cutting customer %d's hair\n",
               id, customer_id);

        // Signal this specific customer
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

    waiting++;

    queue[rear] = id;
    rear = (rear + 1) % MAX_CUSTOMERS;

    printf("Customer %d waits (%d/%d chairs occupied)\n",
           id, waiting, chairs);

    Zem_post(&mutex);

    // Notify an available barber
    Zem_post(&customers);

    // Wait for this customer's haircut to finish
    Zem_wait(&haircut_done[id]);

    printf("Customer %d leaves after haircut\n", id);

    return NULL;
}

int main(int argc, char *argv[]) {

    if (argc != 3) {
        printf("Usage: %s <waiting chairs> <barbers>\n", argv[0]);
        return 1;
    }

    chairs = atoi(argv[1]);
    num_barbers = atoi(argv[2]);

    if (chairs < 1 || chairs > 20 ||
        num_barbers < 1 || num_barbers > MAX_BARBERS) {

        printf("Chairs must be 1-20 and barbers must be 1-10.\n");
        return 1;
    }

    total_customers = chairs + num_barbers + 5;

    pthread_t barber_threads[MAX_BARBERS];
    pthread_t customer_threads[MAX_CUSTOMERS];

    int barber_ids[MAX_BARBERS];
    int customer_ids[MAX_CUSTOMERS];

    Zem_init(&customers, 0);
    Zem_init(&mutex, 1);

    for (int i = 0; i < total_customers; i++) {
        Zem_init(&haircut_done[i], 0);
    }

    printf("Barbershop opened with %d barbers, %d waiting chairs, "
           "and %d customers.\n",
           num_barbers, chairs, total_customers);

    // Start all barber threads
    for (int i = 0; i < num_barbers; i++) {
        barber_ids[i] = i;

        Pthread_create(&barber_threads[i], NULL,
                       barber, &barber_ids[i]);
    }

    // Create customer threads
    for (int i = 0; i < total_customers; i++) {
        customer_ids[i] = i;

        Pthread_create(&customer_threads[i], NULL,
                       customer, &customer_ids[i]);

        usleep(200000);
    }

    // Wait for all customers
    for (int i = 0; i < total_customers; i++) {
        Pthread_join(customer_threads[i], NULL);
    }

    printf("\nAll customers have been handled. Barbershop closing.\n");

    // Mark the shop as closed
    Zem_wait(&mutex);
    shop_closed = 1;
    Zem_post(&mutex);

    // Wake all sleeping barbers so they can exit
    for (int i = 0; i < num_barbers; i++) {
        Zem_post(&customers);
    }

    // Wait for all barber threads to finish
    for (int i = 0; i < num_barbers; i++) {
        Pthread_join(barber_threads[i], NULL);
    }

    printf("All barbers have gone home. Shop closed.\n");

    return 0;
}