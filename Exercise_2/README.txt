Αυτό είναι το readme της άσκησης 2:
Files: pthreads.c , phtreads_ii.c, phtreads_iii.c
Benchmark: plot_1_2.py (Το φτιάξαμε με τη χρήση ΑΙ)
Εκτέλεση:./mutex <threads> <iterations>
        ./rwlock
        ./atomic
Για να τρέξει το plot: make , make plot
Για διαγραφή: make clean

|-----ΠΑΡΑΔΕΙΓΜΑΤΑ ΕΚΤΕΛΕΣΗΣ-----|

Για την εκδοχή (i):
FIRST RUN WITH num_of_threads = 4 and num_of_iterations = 1000000

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.165323 seconds

SECOND RUN WITH SAME VALUES:

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.172979 seconds

THIRD RUN WITH SAME VALUES:

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.176537 seconds

OUTPUTS WITHOUT LOCK AND WITHOUT VOLATILE
Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.000345 seconds


Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.000319 seconds


Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.000401 seconds

OUTPUTS WITHOUT LOCK AND WITH VOLATILE

Shared variable expected value: 4000000
Shared variable computed value: 1309431
Final time: 0.023990 seconds

Shared variable expected value: 4000000
Shared variable computed value: 1589956
Final time: 0.023255 seconds

Shared variable expected value: 4000000
Shared variable computed value: 1319343
Final time: 0.023805 seconds

Παρατηρούμε ότι η μεταβλητή που υπολογίζουμε είναι αρκετά μικρότερη από
αυτό που περιμένουμε κανονικά όταν τρέχουμε το πρόγραμμα χωρίς lock αλλά με volatile.
Αντιθέτως, όταν το τρέχουμε χωρίς lock και χωρίς volatile, οι τιμές είναι ίδιες.

Για την εκδοχή (ii):
FIRST RUN WITH num_of_threads = 4 AND num_of_iterations = 1000000

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.426427 seconds

SECOND RUN WITH SAME VALUES

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.440398 seconds

THIRD RUN WITH SAME VALUES

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.428784 seconds

Για την εκδοχή (iii):
USING __ATOMIC_SEQ_CST

FIRST RUN WITH VALUES num_of_threads = 4 AND num_of_iterations = 1000000 

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.140133 seconds

SECOND RUN WITH SAME VALUES

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.140609 seconds

THIRD RUN WITH SAME VALUES

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.135282 seconds

USING __ATOMIC_RELAXED

FIRST RUN WITH VALUES num_of_threads = 4 AND num_of_iterations = 1000000 

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.153543 seconds

SECOND RUN WITH SAME VALUES

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.137324 seconds

THIRD RUN WITH SAME VALUES

Shared variable expected value: 4000000
Shared variable computed value: 4000000
Final time: 0.146699 seconds

ΠΑΡΑΤΗΡΗΣΕΙΣ:
Με βάση τα αποτελέσματα που πήραμε σε κάθε εκδοχή, παρατηρούμε ότι το πρόγραμμα είναι πιο γρήγορο, 
και αυτό συμβαίνει διότι ούτε καλούμε κάποια συνάρτηση για να κάνει την πράξη shared_count++, ούτε 
έχουμε κάποιο lock για να προσέχουμε αν κάποιο thread θα κοιμηθεί. Επομένως, αφού έχουμε απλώς μία 
εντολή υλικού (hardware), η μόνη επιβάρυνση είναι να μετακινούμε την cache line που κρατάει την μεταβλητή
μεταξύ των επεξεργαστών.
Η δεύτερη πιο γρήγορη εκτέλεση ήταν αυτή με τη χρήση mutex, γιατί για κάθε πρόσθεση χρειαζόμαστε μία 
κλήση για να πάρουμε το lock και μία για να το αφήσουμε καθώς και περιμένουμε και παραπάνω χρόνο για να 
ξυπνήσουν όσοι δεν μπόρεσαν να πάρουν το lock προηγουμένως.
Η πιο αργή εκτέλεση ήταν αυτή με το read-write lock, καθώς είναι πιο περίπλοκη η υλοποίησή του από αυτή του
mutex (ψάχνουμε αριθμό reader και περιμένουμε να τελείωσουν όσοι "γράφουν"). 
Παρατηρούμε επίσης ότι αν αυξήσουμε το πλήθος των νημάτων , κάθε εκδοχή γίνεται πιο αργή όχι πιο γρήγορη! 
Αυτό συμβαίνει γιατί δεν υπάρχει παραλληλία αφού κάθε νήμα "πειράζει" την ίδια μεταβλητή οπότε όσο αυξάνεται 
ο αριθμός των νημάτων τόσο περισσότερη ώρα θέλει για να ολοκληθωρεί το πρόγραμμα.