Αυτό είναι το readme της άσκησης 2:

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
αυτό που περιμένουμε κανονικά.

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
