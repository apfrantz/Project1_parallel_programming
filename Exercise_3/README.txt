README for exercise 3

File : ask3_i.c
Benchmark : plot_1_3.py (Φτιάξαμε το python script με τη χρήση ΑΙ)
Εκτέλεση με την εντολή : ./stats <elements per array>
Για να τρέξει το plot: make , make plot
Για διαγραφή: make clean

Έχουμε φτιάξει μία βοηθητική δομή την :
typedef struct thread_points {
    int id;
    int *array;
    long size;
} thread_points;
η οποία χρησιμοποιείται για να κρατάμε για κάθε thread που δημιουργείται 
ξεχωριστά τις πληροφορίες, ώστε να μπορεί κάθε νήμα να αναλάβει ένα διαφορετικό array.

|-----ΠΑΡΑΔΕΙΓΜΑΤΑ ΕΚΤΕΛΕΣΗΣ-----|

RESULTS AND TIME COMPARISON FOR 20 SIZE ARRAY

Initialization time: 0.000137
Time of serial computation of array (function call): 0.000001
Thread computation time: 0.000449
Serial computation: zeros: 2, ones: 1, greater than one: 17
Parallel computation: zeros: 2, ones: 1, greater than one: 17
Serial computation: zeros: 1, ones: 2, greater than one: 17
Parallel computation: zeros: 1, ones: 2, greater than one: 17
Serial computation: zeros: 3, ones: 3, greater than one: 14
Parallel computation: zeros: 3, ones: 3, greater than one: 14
Serial computation: zeros: 1, ones: 0, greater than one: 19
Parallel computation: zeros: 1, ones: 0, greater than one: 19

RESULTS AND TIME COMPARISON FOR 1000000 SIZE ARRAY

Initialization time: 0.047037
Time of serial computation of array (function call): 0.010623
Thread computation time: 0.004858
Serial computation: zeros: 99697, ones: 100027, greater than one: 800276
Parallel computation: zeros: 99697, ones: 100027, greater than one: 800276
Serial computation: zeros: 100266, ones: 99840, greater than one: 799894
Parallel computation: zeros: 100266, ones: 99840, greater than one: 799894
Serial computation: zeros: 99710, ones: 100057, greater than one: 800233
Parallel computation: zeros: 99710, ones: 100057, greater than one: 800233
Serial computation: zeros: 99200, ones: 99799, greater than one: 801001
Parallel computation: zeros: 99200, ones: 99799, greater than one: 801001

Παρατηρούμε ότι σε μικρό πίνακα (20 στοιχεία ανά πίνακα) ο σειριακός υπολογισμός είναι πιο γρήγορος από τον 
παραλληλοποιημένο, ενώ σε μεγάλο μέγεθος πίνακα (10^6 στοιχεία ανά πίνακα) ο παράλληλος υπολογισμός είναι πιο 
γρήγορος από τον σειριακό. 
Δεν χρειάστηκε συγχρονισμός (δεν έχουμε ούτε locks ούτε atomic operations), διότι κάθε νήμα τρέχει σε διαφορετικό 
πίνακα χωρίς να επηρεάζει ή να επηρεάζεται από τα άλλα.
Μπορούμε να βελτιώσουμε την απόδοση με αλλαγή της δομής array_stats ναι , και αυτό γίνεται αν "αναγκάσουμε" κάθε στοιχείο 
να πιίανει μόνο τη δική του cache line . Αυτό επιτυγχάνεται με την μείωση του μεγέθους της δομής σε 64 Bytes αντί για τα 96 
που είναι τώρα λόγω των long long int.
Σημείωση! 
Με τη χρήση της βοηθητικής δομής thread_points βελτιώνουμε και εμείς τη δομή, γιατί γράφουμε στο all_stats μόνο μία 
φορά στο τέλος! 