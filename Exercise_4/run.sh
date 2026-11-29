#!/bin/bash
# Πειράματα της 1.4 με 4 νήματα. Αλλάζουμε μία παράμετρο τη φορά (οι άλλες μένουν στις τιμές αναφοράς)
# και γράφουμε κάθε εκτέλεση στο raw_results.csv. Τον μέσο όρο τον υπολογίζει το make_plots.py

THREADS=4
REPS=4

# Τιμές αναφοράς
BASE_ACCOUNTS=1000
BASE_TRANS=100000
BASE_PCT=50

echo "experiment,variant,lock,accounts,trans,pct,time,correct" > raw_results.csv

# Τρέχει ένα πείραμα REPS φορές: run_case <πείραμα> <πρόγραμμα> <κλείδωμα> <λογαριασμοί> <συναλλαγές> <ποσοστό>
run_case() {
    exp=$1
    prog=$2
    lock=$3
    acc=$4
    trans=$5
    pct=$6
    for rep in $(seq $REPS)
    do
        out=$(timeout 300 ./$prog $acc $trans $pct $lock $THREADS)
        if [ -z "$out" ]; then
            echo "timeout ή σφάλμα: $prog lock=$lock accounts=$acc trans=$trans pct=$pct"
            continue
        fi
        time=$(echo "$out" | grep "Parallel time" | awk '{print $3}')
        if echo "$out" | grep -q -- "-> CORRECT"; then ok=1; else ok=0; fi
        echo "$exp,$prog,$lock,$acc,$trans,$pct,$time,$ok" >> raw_results.csv
    done
    echo "done $exp $prog lock=$lock accounts=$acc trans=$trans pct=$pct"
}

# Κλειδώματα: 1 = coarse mutex, 2 = coarse rwlock, 3 = fine mutex, 4 = fine rwlock
for lock in 1 2 3 4
do
    # Α: μέγεθος πίνακα λογαριασμών
    for acc in 10 100 1000 10000 100000
    do
        run_case accounts bank $lock $acc $BASE_TRANS $BASE_PCT
    done

    # Β: αριθμός συναλλαγών ανά νήμα
    for trans in 10000 100000 1000000
    do
        run_case trans bank $lock $BASE_ACCOUNTS $trans $BASE_PCT
    done

    # Γ: ποσοστό συναλλαγών ερώτησης υπολοίπου
    for pct in 0 25 50 75 90 100
    do
        run_case pct bank $lock $BASE_ACCOUNTS $BASE_TRANS $pct
    done

    # Δ: επιπλέον δουλειά (50 μs) στο κρίσιμο τμήμα της ερώτησης υπολοίπου.
    # Λιγότερες συναλλαγές (1000), γιατί κάθε ερώτηση κοιμάται. Τρέχουμε και τις δύο εκδόσεις για σύγκριση
    for pct in 0 25 50 75 90 100
    do
        run_case extra bank $lock $BASE_ACCOUNTS 1000 $pct
        run_case extra bank_extra $lock $BASE_ACCOUNTS 1000 $pct
    done
done
