#!/bin/bash
# Τρέχει τα 4 προγράμματα της 1.5 (και το δενδρικό φράγμα με radix 2 και 4)
# για διάφορα νήματα και επαναλήψεις. Κάθε εκτέλεση γράφεται στο raw_results.csv

CORES=4     # πυρήνες του μηχανήματος
REPS=4

echo "variant,threads,iterations,time,correct" > raw_results.csv

for variant in pthread cond sense tree_r2 tree_r4
do
  case $variant in
    pthread) cmd="./barrier_pthread"; extra="" ;;
    cond)    cmd="./barrier_cond";    extra="" ;;
    sense)   cmd="./barrier_sense";   extra="" ;;
    tree_r2) cmd="./barrier_tree";    extra="2" ;;
    tree_r4) cmd="./barrier_tree";    extra="4" ;;
  esac

  for t in 2 4 8
  do
    for it in 1000 10000 100000
    do
      # Με περισσότερα νήματα από πυρήνες, τα φράγματα με αναμονή σε εγρήγορση
      # κοστίζουν πολλά ms ανά φράγμα, οπότε αποφεύγουμε τον μεγάλο αριθμό επαναλήψεων
      if [ $t -gt $CORES ] && [ $it -gt 10000 ]; then
        continue
      fi

      for rep in $(seq $REPS)
      do
        out=$(timeout 300 $cmd $t $it $extra)
        if [ -z "$out" ]; then
          echo "timeout ή σφάλμα: $variant threads=$t iterations=$it"
          continue
        fi
        time=$(echo "$out" | grep "Final time" | awk '{print $3}')
        if echo "$out" | grep -q "correctness check: OK"; then ok=1; else ok=0; fi
        echo "$variant,$t,$it,$time,$ok" >> raw_results.csv
      done
      echo "done $variant threads=$t iterations=$it"
    done
  done
done
