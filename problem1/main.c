//main.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <time.h>

//Global variables for better usage
static int n; // Matrix dimension (n x n)
static long p; //Power (^p)
static int num_of_threads;
static pthread_t *threads;
static int *thread_ids;

//Matrices of the multiplication that the threads are currently working on: C = A * B
static double *mul_A;
static double *mul_B;
static double *mul_C;

//Time between two timestamps in seconds
double time_diff(struct timespec start, struct timespec end){
    return end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

//Allocates an n x n matrix (all zeros)
double *alloc_matrix(){
    double *m = calloc(n * n, sizeof(double));
    if (!m){
        fprintf(stderr, "Calloc failed\n");
        exit(1);
    }
    return m;
}

//Calculates rows first..last-1 of C = A * B
void multiply_rows(double *C, double *A, double *B, int first, int last){
    for (int i = first; i < last; i++){
        for (int j = 0; j < n; j++){
            C[i*n + j] = 0;
        }
        for (int k = 0; k < n; k++){
            for (int j = 0; j < n; j++){
                C[i*n + j] += A[i*n + k] * B[k*n + j];
            }
        }
    }
}

//Every thread calculates its own rows of mul_C
void *thread_func(void *arg){
    int id = *(int *)arg;
    int rows_per_thread = n / num_of_threads;
    int first = id * rows_per_thread;
    int last = first + rows_per_thread;

    //The last thread also takes the rows that are left over
    if (id == num_of_threads - 1){
        last = n;
    }
    multiply_rows(mul_C, mul_A, mul_B, first, last);
    return NULL;
}

//C = A * B, using all the threads
void multiply_parallel(double *C, double *A, double *B){
    int result;

    mul_C = C;
    mul_A = A;
    mul_B = B;

    for (int i = 0; i < num_of_threads; i++){
        thread_ids[i] = i;
        result = pthread_create(&threads[i], NULL, thread_func, &thread_ids[i]);
        if (result != 0){
            fprintf(stderr, "pthread_create failed\n");
            exit(1);
        }
    }

    //Wait for all the threads, the next multiplication needs the whole result
    for (int i = 0; i < num_of_threads; i++){
        pthread_join(threads[i], NULL);
    }
}

//C = A * B, with the serial or the parallel way
void multiply(double *C, double *A, double *B, int parallel){
    if (parallel){
        multiply_parallel(C, A, B);
    }else{
        multiply_rows(C, A, B, 0, n); // first = 0, last = n (the whole matrix)
    }
}

//Returns a new matrix with A^p (binary exponentiation)
double *matrix_power(double *A, int parallel){
    double *res = alloc_matrix();
    double *base = alloc_matrix();
    double *temp = alloc_matrix();
    double *tmp;
    long power = p;

    //res = identity matrix, base = A
    for (int i = 0; i < n; i++){
        res[i*n + i] = 1;
    }
    memcpy(base, A, n * n * sizeof(double));

    while (power > 0){
        if (power % 2 == 1){
            multiply(temp, res, base, parallel);    //temp = res * base
            tmp = res;
            res = temp;
            temp = tmp;
        }
        if (power > 1){
            multiply(temp, base, base, parallel);   //temp = base * base
            tmp = base;
            base = temp;
            temp = tmp;
        }
        power = power / 2;
    }

    free(base);
    free(temp);
    return res;
}

int main(int argc, char *argv[]){
    if (argc != 4){
        fprintf(stderr, "Usage: %s <matrix_size_n> <power_p> <number_of_threads>\n", argv[0]);
        return 1;
    }

    struct timespec start;
    struct timespec end;
    double init_time;
    double serial_time;
    double parallel_time;
    int ok = 1;

    n = atoi(argv[1]);
    p = atol(argv[2]);
    num_of_threads = atoi(argv[3]);

    if (n <= 0 || p < 0 || num_of_threads <= 0){
        fprintf(stderr, "Matrix size and number of threads must be positive integers and power must not be negative\n");
        return 1;
    }
    //More threads than rows would not help
    if (num_of_threads > n){
        num_of_threads = n;
    }

    threads = malloc(num_of_threads * sizeof(pthread_t));
    thread_ids = malloc(num_of_threads * sizeof(int));
    if (!threads || !thread_ids){
        fprintf(stderr, "Malloc failed\n");
        return 1;
    }

    //Step 1: create and initialize the random matrix
    clock_gettime(CLOCK_MONOTONIC, &start);
    double *A = alloc_matrix();
    srand(12345);
    for (int i = 0; i < n * n; i++){
        A[i] = 2.0 * rand() / RAND_MAX / n;     //values from 0 to 2/n, so A^p neither explodes nor vanishes
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    init_time = time_diff(start, end);

    //Step 2: serial algorithm
    clock_gettime(CLOCK_MONOTONIC, &start);
    double *result_serial = matrix_power(A, 0);
    clock_gettime(CLOCK_MONOTONIC, &end);
    serial_time = time_diff(start, end);

    //Step 3: parallel algorithm
    clock_gettime(CLOCK_MONOTONIC, &start);
    double *result_parallel = matrix_power(A, 1);
    clock_gettime(CLOCK_MONOTONIC, &end);
    parallel_time = time_diff(start, end);

    //Step 4: check that both algorithms give the same result
    for (int i = 0; i < n * n; i++){
        if (fabs(result_serial[i] - result_parallel[i]) > 1e-9){
            ok = 0;
        }
    }

    printf("Matrix size: %d x %d, power: %ld, threads: %d\n", n, n, p, num_of_threads);
    printf("Initialization time: %f seconds\n", init_time);
    printf("Serial time: %f seconds\n", serial_time);
    printf("Parallel time: %f seconds\n", parallel_time);
    printf("Speedup: %f\n", serial_time / parallel_time);
    printf("Verification: %s\n", ok ? "OK" : "FAILED");
    //Line for the run.sh script
    printf("CSV,%d,%ld,%d,%.6f,%.6f,%.6f,%.3f,%d\n",
           n, p, num_of_threads, init_time, serial_time, parallel_time, serial_time / parallel_time, ok);

    free(A);
    free(result_serial);
    free(result_parallel);
    free(threads);
    free(thread_ids);
    return 0;
}