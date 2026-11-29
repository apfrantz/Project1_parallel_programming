// bank.c
// Askisi 1.4
//
// Compile: make    (ή: gcc -O2 -Wall -pthread bank.c -o bank)
// Run:     ./bank <accounts> <trans_per_thread> <pct_balance> <lock 1-4> <threads>
//
// lock: 1 = coarse mutex, 2 = coarse rwlock, 3 = fine mutex, 4 = fine rwlock

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAX_INIT_BALANCE 10000
#define MAX_TRANSFER     500

typedef struct {
    int       id;
    int       num_trans;     // number of transactions
    double    percentage;    // % ερωτήσεων υπολοίπου
    unsigned  seed;          // αρχικός σπόρος για rand_r
    long long local_sum;     // ιδιωτικό άθροισμα υπολοίπων που διάβασε
} thread_arg_t;

/* ---------------- Κοινόχρηστα δεδομένα ---------------- */
int   accounts_num;
long *accounts;
int   lock_id;

// coarse-grained: ένα κλείδωμα για όλο τον πίνακα
pthread_mutex_t  global_mutex;
pthread_rwlock_t global_rwlock;

// fine-grained: ένα κλείδωμα ανά λογαριασμό (πίνακες)
pthread_mutex_t  *acc_mutex  = NULL;
pthread_rwlock_t *acc_rwlock = NULL;

/* ---------------- Βοηθητικά ---------------- */
double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

long long total_balance(void) {
    long long s = 0;
    for (int i = 0; i < accounts_num; i++)
        s += accounts[i];
    return s;
}

/* ---------------- Οι δύο βασικές λειτουργίες ---------------- */

// Μεταφέρει amount από τον from στον to. Επιστρέφει 1 αν έγινε, 0 αν όχι.
int transfer(int from, int to, long amount) {
    // Μεταφορά στον ίδιο λογαριασμό = καμία αλλαγή (και αποφεύγουμε διπλό lock)
    if (from == to)
        return 0;

    int ok = 0;

    // Fine-grained: κλειδώνουμε πάντα πρώτα τον μικρότερο δείκτη (αποφυγή deadlock)
    int first;
    if (from < to) {
        first = from;
    } else {
        first = to;
    }

    int second;
    if (from < to) {
        second = to;
    } else {
        second = from;
    }

    switch (lock_id) {
    case 1: // coarse mutex
        pthread_mutex_lock(&global_mutex);
        if (accounts[from] >= amount) {
            accounts[from] -= amount;
            accounts[to] += amount;
            ok = 1;
        }
        pthread_mutex_unlock(&global_mutex);
        break;

    case 2: // coarse rwlock (η μεταφορά γράφει, άρα write lock)
        pthread_rwlock_wrlock(&global_rwlock);
        if (accounts[from] >= amount) {
            accounts[from] -= amount;
            accounts[to] += amount;
            ok = 1;
        }
        pthread_rwlock_unlock(&global_rwlock);
        break;

    case 3: // fine mutex
        pthread_mutex_lock(&acc_mutex[first]);
        pthread_mutex_lock(&acc_mutex[second]);
        if (accounts[from] >= amount) {
            accounts[from] -= amount;
            accounts[to] += amount;
            ok = 1;
        }
        pthread_mutex_unlock(&acc_mutex[second]);
        pthread_mutex_unlock(&acc_mutex[first]);
        break;

    case 4: // fine rwlock (write lock και στους δύο)
        pthread_rwlock_wrlock(&acc_rwlock[first]);
        pthread_rwlock_wrlock(&acc_rwlock[second]);
        if (accounts[from] >= amount) {
            accounts[from] -= amount;
            accounts[to] += amount;
            ok = 1;
        }
        pthread_rwlock_unlock(&acc_rwlock[second]);
        pthread_rwlock_unlock(&acc_rwlock[first]);
        break;
    }
    return ok;
}

// Διαβάζει το υπόλοιπο του λογαριασμού idx και το επιστρέφει.
long get_balance(int idx) {
    long value = 0;

    switch (lock_id) {
    case 1: // coarse mutex
        pthread_mutex_lock(&global_mutex);
        value = accounts[idx];
        pthread_mutex_unlock(&global_mutex);
        break;

    case 2: // coarse rwlock (ανάγνωση, άρα read lock)
        pthread_rwlock_rdlock(&global_rwlock);
        value = accounts[idx];
        pthread_rwlock_unlock(&global_rwlock);
        break;

    case 3: // fine mutex
        pthread_mutex_lock(&acc_mutex[idx]);
        value = accounts[idx];
        pthread_mutex_unlock(&acc_mutex[idx]);
        break;

    case 4: // fine rwlock
        pthread_rwlock_rdlock(&acc_rwlock[idx]);
        value = accounts[idx];
        pthread_rwlock_unlock(&acc_rwlock[idx]);
        break;
    }
    return value;
}

/* ---------------- Συνάρτηση νήματος ---------------- */
void *thread_func(void *arg) {
    thread_arg_t *t = (thread_arg_t *)arg;

    // Τοπικός σπόρος και τοπικό άθροισμα. Αλλάζουν σε κάθε συναλλαγή, και αν τα
    // γράφαμε απευθείας στο args[] (που είναι στη σειρά στη μνήμη) τα γειτονικά
    // νήματα θα μοιράζονταν την ίδια cache line και θα καθυστερούσαν χωρίς λόγο
    unsigned  seed = t->seed;
    long long sum  = 0;

    for (int i = 0; i < t->num_trans; i++) {
        // τυχαίο ποσοστό 0..100
        double r = ((double)rand_r(&seed) / RAND_MAX) * 100.0;

        if (r < t->percentage) {
            // ερώτηση υπολοίπου
            int idx = rand_r(&seed) % accounts_num;
            sum += get_balance(idx);
        } else {
            // μεταφορά χρημάτων
            int  from   = rand_r(&seed) % accounts_num;
            int  to     = rand_r(&seed) % accounts_num;
            long amount = rand_r(&seed) % MAX_TRANSFER + 1;
            transfer(from, to, amount);
        }
    }
    t->local_sum = sum;
    return NULL;
}

int main(int argc, char *argv[]) {

    if (argc != 6) {
        fprintf(stderr, "Usage: %s <accounts> <trans_per_thread> <pct_balance> <lock 1-4> <threads>\n", argv[0]);
        return 1;
    }

    accounts_num = atoi(argv[1]);
    if (accounts_num < 2) {
        fprintf(stderr, "Error: Accounts number must be >= 2\n");
        return 1;
    }
    int exchange_num = atoi(argv[2]);
    if (exchange_num <= 0) {
        fprintf(stderr, "Error: Exchange number must be > 0\n");
        return 1;
    }
    double percentage = atof(argv[3]);
    if (percentage < 0.0 || percentage > 100.0) {
        fprintf(stderr, "Error: Percentage must be in [0,100]\n");
        return 1;
    }
    lock_id = atoi(argv[4]);
    if (lock_id < 1 || lock_id > 4) {
        fprintf(stderr, "Error: Lock must be in [1,4]\n");
        return 1;
    }
    int num_of_threads = atoi(argv[5]);
    if (num_of_threads <= 0) {
        fprintf(stderr, "Error: Number of threads must be > 0\n");
        return 1;
    }

    /* ---- Δέσμευση και αρχικοποίηση πίνακα ---- */
    accounts = malloc(accounts_num * sizeof(long));
    if (!accounts) {
        fprintf(stderr, "Error: Malloc failed.\n");
        return 1;
    }
    unsigned seed = 59612;
    for (int i = 0; i < accounts_num; i++) {
        accounts[i] = rand_r(&seed) % MAX_INIT_BALANCE + 1;
    }

    long long initial_total = total_balance();

    /* ---- Αρχικοποίηση κλειδωμάτων ---- */
    pthread_mutex_init(&global_mutex, NULL);
    pthread_rwlock_init(&global_rwlock, NULL);

    if (lock_id == 3) {
        acc_mutex = malloc(accounts_num * sizeof(pthread_mutex_t));
        if (!acc_mutex) { fprintf(stderr, "Error: Malloc failed.\n"); return 1; }
        for (int i = 0; i < accounts_num; i++)
            pthread_mutex_init(&acc_mutex[i], NULL);
    } else if (lock_id == 4) {
        acc_rwlock = malloc(accounts_num * sizeof(pthread_rwlock_t));
        if (!acc_rwlock) { fprintf(stderr, "Error: Malloc failed.\n"); return 1; }
        for (int i = 0; i < accounts_num; i++)
            pthread_rwlock_init(&acc_rwlock[i], NULL);
    }

    /* ---- Δημιουργία νημάτων ---- */
    pthread_t    *threads = malloc(num_of_threads * sizeof(pthread_t));
    thread_arg_t *args    = malloc(num_of_threads * sizeof(thread_arg_t));
    if (!threads || !args) {
        fprintf(stderr, "Error: Malloc failed.\n");
        return 1;
    }

    double t0 = now_sec();

    for (int i = 0; i < num_of_threads; i++) {
        args[i].id         = i;
        args[i].num_trans  = exchange_num;
        args[i].percentage = percentage;
        args[i].seed       = 1000 + i;   // διαφορετικός σπόρος ανά νήμα
        args[i].local_sum  = 0;
        if (pthread_create(&threads[i], NULL, thread_func, &args[i]) != 0) {
            fprintf(stderr, "Error: pthread_create failed.\n");
            return 1;
        }
    }
    for (int i = 0; i < num_of_threads; i++)
        pthread_join(threads[i], NULL);

    double t1 = now_sec();

    /* ---- Επαλήθευση και εκτύπωση ---- */
    long long final_total = total_balance();
    int ok = (initial_total == final_total);
    for (int i = 0; i < accounts_num && ok; i++) {
        if (accounts[i] < 0) {
            ok = 0;
        }
    }

    // Άθροισμα όλων των υπολοίπων που διάβασαν τα νήματα (τα ιδιωτικά τους αθροίσματα)
    long long balances_read = 0;
    for (int i = 0; i < num_of_threads; i++)
        balances_read += args[i].local_sum;

    printf("Lock=%d Threads=%d Accounts=%d Trans/thread=%d Balance%%=%.1f\n",
           lock_id, num_of_threads, accounts_num, exchange_num, percentage);
    printf("Parallel time: %.6f sec\n", t1 - t0);
    printf("Sum of balances read: %lld\n", balances_read);
    printf("Total before=%lld after=%lld -> %s\n",
           initial_total, final_total, ok ? "CORRECT" : "INCORRECT");

    /* ---- Καθαρισμός ---- */
    pthread_mutex_destroy(&global_mutex);
    pthread_rwlock_destroy(&global_rwlock);
    if (acc_mutex) {
        for (int i = 0; i < accounts_num; i++)
            pthread_mutex_destroy(&acc_mutex[i]);
        free(acc_mutex);
    }
    if (acc_rwlock) {
        for (int i = 0; i < accounts_num; i++)
            pthread_rwlock_destroy(&acc_rwlock[i]);
        free(acc_rwlock);
    }
    free(threads);
    free(args);
    free(accounts);

    return ok ? 0 : 1;
}
