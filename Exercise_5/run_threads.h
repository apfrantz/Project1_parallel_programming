#ifndef RUN_THREADS_H
#define RUN_THREADS_H


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>


void barrier_init(void);
void barrier_destroy(void);


//Creates the threads, waits for them and returns the time in seconds
static double run_threads(int num_of_threads, int iterations, int check,
                          void *(*thread_func)(void *)) { // for each different "thread_func()" (in "Barrier_Pthreads.c", "Barrier_cond.c" and "Barrier_sence.c")
   struct timespec start;
    struct timespec end;
    int result;

    pthread_t *threads = malloc(num_of_threads * sizeof(pthread_t));
    if (!threads) {
        fprintf(stderr, "Malloc failed\n");
        exit(1);
    }

    num_of_iterations = iterations;
    check_mode = check;
    arrived = 0;
    barrier_init();

    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < num_of_threads; i++) {
        result = pthread_create(&threads[i], NULL, thread_func, NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_create failed\n");
            exit(1);
        }
    }

    for (int i = 0; i < num_of_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    barrier_destroy();
    free(threads);

    return end.tv_sec - start.tv_sec +
           (end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

#endif //RUN_THREADS_H