//Barrier_tree.c
//Askisi 1.5 (iv) - combining tree barrier

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

//Global variables for better usage
static int num_of_threads;
static int num_of_iterations;
static int check_mode = 0;          //1 = run for correctness check, 0 = timed run
static int arrived = 0;            //used only in the correctness check
static int check_failed = 0;        //set to 1 if a thread leaves the barrier too early

#define CHECK_ITERATIONS 1000

//Combining tree barrier (with sense reversal)
//Every node of the tree counts how many of its children have arrived.
//The LAST child that arrives at a node goes up to the parent. The thread that
//completes the root releases all the threads, by flipping global_sense
typedef struct tree_node{
    int count;                      //children that have arrived
    int expected;                   //total children of this node
    struct tree_node *parent;       //NULL for the root
} __attribute__((aligned(64))) tree_node;   //one node per cache line, so no false sharing

static int radix = 2;               //max children per node (threads for the leaves, nodes for the others)
static tree_node *nodes;
static int global_sense __attribute__((aligned(64)));

static int min_int(int a, int b){
    if (a < b){
        return a;
    }
    return b;
}

//Builds the tree level by level, starting from the leaves.
//Thread tid beints to leaf number tid / radix
void barrier_init(void){
    int total_nodes = 0;
    int level_count = num_of_threads;
    do{
        level_count = (level_count + radix - 1) / radix;
        total_nodes += level_count;
    } while (level_count > 1);

    nodes = aligned_alloc(64, total_nodes * sizeof(tree_node));
    if (!nodes){
        fprintf(stderr, "Allocation failed\n");
        exit(1);
    }
    memset(nodes, 0, total_nodes * sizeof(tree_node));
    global_sense = 0;

    //Leaves
    int level_start = 0;
    level_count = (num_of_threads + radix - 1) / radix;
    for (int i = 0; i < level_count; i++){
        nodes[i].expected = min_int(radix, num_of_threads - i * radix);
    }

    //Upper levels, until we reach the root
    while (level_count > 1){
        int next_start = level_start + level_count;
        int next_count = (level_count + radix - 1) / radix;
        for (int i = 0; i < level_count; i++){
            nodes[level_start + i].parent = &nodes[next_start + i / radix];
        }
        for (int j = 0; j < next_count; j++){
            nodes[next_start + j].expected = min_int(radix, level_count - j * radix);
        }
        level_start = next_start;
        level_count = next_count;
    }
}

void barrier_wait(int tid, int *local_sense){
    tree_node *node = &nodes[tid / radix];

    *local_sense = !(*local_sense);

    while (1){
        if (__atomic_add_fetch(&node->count, 1, __ATOMIC_SEQ_CST) == node->expected){
            //I am the last one at this node: reset it for the next use and continue
            __atomic_store_n(&node->count, 0, __ATOMIC_RELAXED);
            if (node->parent == NULL){
                //I completed the root: release everybody
                __atomic_store_n(&global_sense, *local_sense, __ATOMIC_RELEASE);
                return;
            }
            node = node->parent;
        }else{
            //Somebody else will go up for me, I just wait for the release
            while (__atomic_load_n(&global_sense, __ATOMIC_ACQUIRE) != *local_sense){
                //busy waiting
            }
            return;
        }
    }
}

void barrier_destroy(void){
    free(nodes);
}


//Every thread executes the loop of the exercise: wait at the barrier N times
void *thread_func(void *arg){
    int tid = *(int *)arg;
    int local_sense = 0;            //every thread has its own sense

    if (check_mode){
        for (int i = 0; i < num_of_iterations; i++){
            //In iteration i, after the barrier ALL threads must have arrived (i + 1) times
            __atomic_add_fetch(&arrived, 1, __ATOMIC_SEQ_CST);
            barrier_wait(tid, &local_sense);
            if (__atomic_load_n(&arrived, __ATOMIC_SEQ_CST) < (i + 1) * num_of_threads){
                __atomic_store_n(&check_failed, 1, __ATOMIC_SEQ_CST);
            }
        }
    }else{
        for (int i = 0; i < num_of_iterations; i++){
            barrier_wait(tid, &local_sense);
        }
    }
    return NULL;
}

//Creates the threads, waits for them and returns the time in seconds
double run_threads(int iterations, int check){
    struct timespec start;
    struct timespec end;
    int result;

    pthread_t *threads = malloc(num_of_threads * sizeof(pthread_t));
    int *thread_ids = malloc(num_of_threads * sizeof(int));
    if (!threads || !thread_ids){
        fprintf(stderr, "Malloc failed\n");
        exit(1);
    }

    num_of_iterations = iterations;
    check_mode = check;
    arrived = 0;
    barrier_init();

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < num_of_threads; i++){
        thread_ids[i] = i;
        result = pthread_create(&threads[i], NULL, thread_func, &thread_ids[i]);
        if (result != 0){
            fprintf(stderr, "pthread_create failed\n");
            exit(1);
        }
    }
    for (int i = 0; i < num_of_threads; i++){
        pthread_join(threads[i], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    barrier_destroy();
    free(threads);
    free(thread_ids);
    return end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

int main(int argc, char *argv[]){
    if (argc != 3 && argc != 4){
        fprintf(stderr, "Usage: %s <number_of_threads> <number_of_iterations> [radix]\n", argv[0]);
        return 1;
    }

    int iterations;
    double final_time;

    num_of_threads = atoi(argv[1]);
    iterations = atoi(argv[2]);
    if (argc == 4){
        radix = atoi(argv[3]);
    }
    if (radix < 2){
        fprintf(stderr, "Radix must be at least 2\n");
        return 1;
    }

    if (num_of_threads <= 0 || iterations <= 0){
        fprintf(stderr, "Number of threads and number of iterations must be positive integers\n");
        return 1;
    }

    //First a short run that checks that the barrier is correct (not timed)
    run_threads(CHECK_ITERATIONS, 1);

    //Then the timed run, with nothing else inside the loop except the barrier
    final_time = run_threads(iterations, 0);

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
