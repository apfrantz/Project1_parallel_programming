//Barrier_pthreads.c
//Askisi 1.5 (i) - pthread_barrier

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>


static int num_of_threads;
static int num_of_iterations;
static int check_mode = 0; //=1: run for correctness check,=0: timed run
static int arrived = 0; //used only in the correctness check
static int check_failed = 0; //set to 1 if a thread leaves the barrier too early

#define CHECK_ITERATIONS 1000

static pthread_barrier_t barrier;

#include "run_threads.h" // run_threads function

void barrier_init(void){
    if (pthread_barrier_init(&barrier, NULL, num_of_threads) != 0){
        fprintf(stderr, "pthread_barrier_init failed\n");
        exit(1);
    }
}

void barrier_destroy(void){
    pthread_barrier_destroy(&barrier);
}


//Every thread executes the loop of the exercise: wait at the barrier N times
static void *thread_func(void *arg){  // static to avoid conflict
    if (check_mode){
        for (int i = 0; i < num_of_iterations; i++){
            //In iteration i, after the barrier ALL threads must have arrived (i + 1) times
            __atomic_add_fetch(&arrived, 1, __ATOMIC_SEQ_CST); // arrived++
            pthread_barrier_wait(&barrier);
            if (__atomic_load_n(&arrived, __ATOMIC_SEQ_CST) < (i + 1) * num_of_threads){
                __atomic_store_n(&check_failed, 1, __ATOMIC_SEQ_CST); // failed
            }
        }
    }else{
        for (int i = 0; i < num_of_iterations; i++){
            pthread_barrier_wait(&barrier);
        }
    }
    return NULL;
}

int main(int argc, char *argv[]){
    if (argc != 3){
        fprintf(stderr, "Usage: %s <number_of_threads> <number_of_iterations>\n", argv[0]);
        return 1;
    }

    int iterations;
    double final_time;

    num_of_threads = atoi(argv[1]);
    iterations = atoi(argv[2]);

    if (num_of_threads <= 0 || iterations <= 0){
        fprintf(stderr, "Number of threads and number of iterations must be positive integers\n");
        return 1;
    }

    //First a short run that checks that the barrier is correct (not timed)
    run_threads(num_of_threads, CHECK_ITERATIONS, 1, thread_func);

    //Then the timed run, with nothing else inside the loop except the barrier
    final_time = run_threads(num_of_threads, iterations, 0, thread_func);

    printf("Number of threads: %d\n", num_of_threads);
    printf("Number of iterations: %d\n", iterations);
    if (check_failed){
        printf("Barrier correctness check: FAILED\n");
    }else{
        printf("Barrier correctness check: OK\n");
    }
    printf("Final time: %f seconds\n", final_time);
    printf("Time per barrier: %f microseconds\n", final_time / iterations * 1000000.0);

    if (check_failed){
        return 1;
    }
    return 0;
}
