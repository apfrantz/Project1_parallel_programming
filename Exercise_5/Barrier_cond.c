//Barrier_cond.c
//Askisi 1.5 (ii) - lock and condition variable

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

//Barrier with lock and condition variable (like pth_cond_bar.c of the book)
static int counter;                 //threads that have arrived at the barrier
static int generation;             //how many times the barrier has been completed
static pthread_mutex_t barrier_mutex;
static pthread_cond_t barrier_cond;


#include "run_threads.h" // run_threads function

void barrier_init(void){
    counter = 0;
    generation = 0;
    pthread_mutex_init(&barrier_mutex, NULL);
    pthread_cond_init(&barrier_cond, NULL);
}

void barrier_wait(void){

    pthread_mutex_lock(&barrier_mutex);
    int my_generation = generation;
    counter++;
    if (counter == num_of_threads){
        //Last thread: reset the barrier for the next use and wake up everyone
        counter = 0;
        generation++;
        pthread_cond_broadcast(&barrier_cond);
    }else{
        //Sleep until the barrier is completed. The loop protects from spurious wakeups
        while (generation == my_generation){
            pthread_cond_wait(&barrier_cond, &barrier_mutex);
        }
    }
    pthread_mutex_unlock(&barrier_mutex);
}

void barrier_destroy(void){
    pthread_mutex_destroy(&barrier_mutex);
    pthread_cond_destroy(&barrier_cond);
}


//Every thread executes the loop of the exercise: wait at the barrier N times
static void *thread_func(void *arg){  // static to avoid conflict
    if (check_mode){
        for (int i = 0; i < num_of_iterations; i++){
            //In iteration i, after the barrier ALL threads must have arrived (i + 1) times
            __atomic_add_fetch(&arrived, 1, __ATOMIC_SEQ_CST);
            barrier_wait();
            if (__atomic_load_n(&arrived, __ATOMIC_SEQ_CST) < (i + 1) * num_of_threads){
                __atomic_store_n(&check_failed, 1, __ATOMIC_SEQ_CST);
            }
        }
    }else{
        for (int i = 0; i < num_of_iterations; i++){
            barrier_wait();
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
