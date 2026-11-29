#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>

//Global variables
#define NUM_THREADS 4

typedef struct {
    long long int nr_of_elements_equal_to_zero;
    long long int nr_of_elements_equal_to_one;
    long long int nr_of_elements_greater_than_one;
} array_stats;

array_stats all_stats[NUM_THREADS];

//Helper struct
typedef struct thread_points {
    int id;
    int *array;
    long size;
} thread_points;

//Function that analizes the 4 arrays
void array_sum(int *array[NUM_THREADS], long size, array_stats *func_array)
{
    long long int zero_count = 0;
    long long int one_count = 0;
    long long int larger_than_one = 0;

    for (int i = 0; i < NUM_THREADS; i++)
    {
        for (long j = 0; j < size; j++)
        {
            if (array[i][j] == 0)
                zero_count++;
            else if (array[i][j] == 1)
                one_count++;
            else if (array[i][j] > 1)
                larger_than_one++;
        }
        func_array[i].nr_of_elements_equal_to_zero = zero_count;
        func_array[i].nr_of_elements_equal_to_one = one_count;
        func_array[i].nr_of_elements_greater_than_one = larger_than_one;
        zero_count = 0;
        one_count = 0;
        larger_than_one = 0;
    }
}

//Thread function for computation
void *thread_func(void *arg)
{
    long long int zero_count = 0;
    long long int one_count = 0;
    long long int larger_than_one = 0;
    thread_points *func_th;

    func_th = (thread_points *)arg;
    for (long j = 0; j < func_th->size; j++)
    {
        if (func_th->array[j] == 0)
            zero_count++;
        else if (func_th->array[j] == 1)
            one_count++;
        else if (func_th->array[j] > 1)
            larger_than_one++;
    }
    all_stats[func_th->id].nr_of_elements_equal_to_zero = zero_count;
    all_stats[func_th->id].nr_of_elements_equal_to_one = one_count;
    all_stats[func_th->id].nr_of_elements_greater_than_one = larger_than_one;

    return NULL;
}

int main(int argc, char *argv[]) 
{
    if (argc != 2) 
    {
        fprintf(stderr, "Usage: %s <array_size>\n", argv[0]);
        return 1;
    }
    int result;
    double time_of_op;
    int *array[NUM_THREADS];
    long size;
    bool flag = true;
    //Max and min for rand()
    int max_r = 9;
    int min_r = 0;
    //Timepec struct for time calculation
    struct timespec start;
    struct timespec end;
    double initial_time;
    double thread_time;
    clockid_t clk = CLOCK_MONOTONIC;
    //Array for function
    array_stats func_array[NUM_THREADS];
    thread_points th_p[NUM_THREADS];
    
    //Size of array through command line
    size = atol(argv[1]);
    
    //Size check
    if (size <= 0)
    {
        fprintf(stderr, "Size must be positive number\n");
        return 1;
    }

    clock_gettime(clk, &start);
    for (int i = 0; i < NUM_THREADS; i++)
    {
       array[i] = malloc(size * sizeof(int));
       if (!array[i])
       {
            fprintf(stderr, "Malloc failed\n");
            return 1;
       }
       for (long j = 0; j < size; j++)
       {
            //Filling the arrays
            array[i][j] = rand() % (max_r - min_r + 1) + min_r; 
       }
    }
    clock_gettime(clk, &end);
    initial_time = end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
    //Function call
    clock_gettime(clk, &start);
    array_sum(array, size, func_array);
    clock_gettime(clk, &end);
    time_of_op = end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
    //Thread creation
    pthread_t *threads = malloc(NUM_THREADS * sizeof(pthread_t));
    if (!threads)
    {
        fprintf(stderr, "Thread allocation failed\n");
        return 1;
    }
    clock_gettime(clk, &start);
    for (int i = 0; i < NUM_THREADS; i++)
    {
        th_p[i].id = i;
        th_p[i].array = array[i];
        th_p[i].size = size;
        result = pthread_create(&threads[i], NULL, thread_func, &th_p[i]);
        if (result != 0)
        {
            fprintf(stderr, "Thread creation failed\n");
            free(threads);
            return 1;
        }
    }
    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }
    clock_gettime(clk, &end);
    thread_time = end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
    //PRINTS FOR TIMES AND RESULTS
    printf("Initialization time: %f\n", initial_time);
    printf("Time of serial computation of array (function call): %f\n", time_of_op);
    printf("Thread computation time: %f\n", thread_time);
    for (int i = 0; i < NUM_THREADS; i++)
    {
        //Serial computation results
        printf("Serial computation: zeros: %lld, ones: %lld, greater than one: %lld\n", 
        func_array[i].nr_of_elements_equal_to_zero, func_array[i].nr_of_elements_equal_to_one, 
        func_array[i].nr_of_elements_greater_than_one);
        //Parallel computation results
        printf("Parallel computation: zeros: %lld, ones: %lld, greater than one: %lld\n", 
        all_stats[i].nr_of_elements_equal_to_zero, all_stats[i].nr_of_elements_equal_to_one, 
        all_stats[i].nr_of_elements_greater_than_one);
        if (func_array[i].nr_of_elements_equal_to_zero != all_stats[i].nr_of_elements_equal_to_zero 
        || func_array[i].nr_of_elements_equal_to_one != all_stats[i].nr_of_elements_equal_to_one 
        || func_array[i].nr_of_elements_greater_than_one != all_stats[i].nr_of_elements_greater_than_one)
        {
            flag = false;   
        }
    }
    if (flag == false)
    {
        fprintf(stderr, "Error, results don't match\n");
        free(threads);
        for (int i = 0; i < NUM_THREADS; i++)
        {
            free(array[i]);
        }
        return 1;
    } else {
        printf("Success, results match\n");
    }
    free(threads);
    for (int i = 0; i < NUM_THREADS; i++)
    {
        free(array[i]);
    }
    return 0;
}