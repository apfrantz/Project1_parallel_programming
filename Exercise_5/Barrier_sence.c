//Barrier_sence.c
//Askisi 1.5 (iii) - sense-reversal centralized barrier

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

static int num_of_threads;
static int num_of_iterations;
static int check_mode = 0;
static int arrived = 0;
static int check_failed = 0;

#define CHECK_ITERATIONS 1000

//Sense-reversal centralized barrier (busy waiting, but reusable)
//The two variables are in different cache lines so that the threads that
//spin on global_sense are not disturbed by the threads that increase the counter
static int barrier_count __attribute__((aligned(64)));      //threads that have arrived
static int global_sense __attribute__((aligned(64)));       //flips every time the barrier completes


#include "run_threads.h" // run_threads function

void barrier_init(void){
    barrier_count = 0;
    global_sense = 0;
}

void barrier_wait(int *local_sense){

    //Every thread flips its own sense: this is the value that global_sense will get when the barrier completes
    *local_sense = !(*local_sense);

    if (__atomic_add_fetch(&barrier_count, 1, __ATOMIC_SEQ_CST) == num_of_threads){
        //Last thread: reset the counter FIRST, then release the others by flipping global_sense
        __atomic_store_n(&barrier_count, 0, __ATOMIC_RELAXED);
        __atomic_store_n(&global_sense, *local_sense, __ATOMIC_RELEASE);
    }else{
        //Busy waiting until global_sense gets the value of my local_sense
        while (__atomic_load_n(&global_sense, __ATOMIC_ACQUIRE) != *local_sense){
            //busy waiting
        }
    }
}

void barrier_destroy(void){
}


//Every thread executes the loop of the exercise: wait at the barrier N times
static void *thread_func(void *arg){  // static to avoid conflict
    int local_sense = 0;            //every thread has its own sense

    if (check_mode){
        for (int i = 0; i < num_of_iterations; i++){
            //In iteration i, after the barrier ALL threads must have arrived (i + 1) times
            __atomic_add_fetch(&arrived, 1, __ATOMIC_SEQ_CST);
            barrier_wait(&local_sense);
            if (__atomic_load_n(&arrived, __ATOMIC_SEQ_CST) < (i + 1) * num_of_threads){
                __atomic_store_n(&check_failed, 1, __ATOMIC_SEQ_CST);
            }
        }
    }else{
        for (int i = 0; i < num_of_iterations; i++){
            barrier_wait(&local_sense);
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
        return 2;
    }
    return 0;
}
