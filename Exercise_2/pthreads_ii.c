//Askisi 1.2 (ii)
//Same as (i) but with different lock

#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdlib.h>


//Global variables for better usage
static long shared_count;
static long num_of_iterations;
static pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;

void *thread_func(void *arg) 
{
    (void)arg;
    for (long i = 0; i < num_of_iterations; i++)
    {
        pthread_rwlock_wrlock(&rwlock);
        shared_count++;
        pthread_rwlock_unlock(&rwlock);
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <number_of_threads> <number_of_iterations>\n", argv[0]);
        return 1;
    }
    int num_of_threads;
    //Variable that all threads increase
    shared_count = 0;
    struct timespec start;
    struct timespec end;
    const pthread_attr_t *attr = NULL;
    clockid_t clk = CLOCK_MONOTONIC;
    double final_time;
    int result;

    num_of_threads = atoi(argv[1]);
    num_of_iterations = atol(argv[2]);

    if (num_of_threads <= 0 || num_of_iterations <= 0)
    {
        fprintf(stderr, "Number of threads and number of iterations must be positive integers\n");
        return 1;
    }

    pthread_t *threads = malloc(num_of_threads * sizeof(pthread_t));
    if (!threads)
    {
        fprintf(stderr, "Malloc failed\n");
        return 1;
    }
    clock_gettime(clk, &start);
    for (int i = 0; i < num_of_threads; i++)
    {
        result = pthread_create(&threads[i], attr, thread_func, NULL);
        if (result != 0)
        {
            fprintf(stderr, "pthread_create failed\n");
            free(threads);
            return 1;
        }
    }
    
    for (int i = 0; i < num_of_threads; i++)
    {
        pthread_join(threads[i], NULL);
    }
    clock_gettime(clk, &end);
    final_time = end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1000000000.0;

    printf("Shared variable expected value: %ld\n", num_of_threads * num_of_iterations);
    printf("Shared variable computed value: %ld\n", shared_count);
    printf("Final time: %f seconds\n", final_time);

    free(threads);
    pthread_rwlock_destroy(&rwlock);
    return 0;
}

