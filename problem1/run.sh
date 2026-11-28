#!/bin/bash
# Τρέχει όλα τα πειράματα της 1.1 (4 νήματα). Κάθε εκτέλεση γράφεται σε μία γραμμή
# στο raw_results.csv. Τον μέσο όρο των 4 επαναλήψεων τον υπολογίζει το make_plots.py

echo "n,p,threads,t_init,t_serial,t_parallel,speedup,verified" > raw_results.csv

for n in 50 128 256 512 1024
do
  for p in 64 96 100
  do
    for rep in 1 2 3 4
    do
      ./main $n $p 4 | grep CSV | cut -d, -f2- >> raw_results.csv
    done
    echo "done n=$n p=$p"
  done
done
