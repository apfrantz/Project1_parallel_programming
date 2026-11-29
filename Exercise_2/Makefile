# Makefile for Askisi 1.2
# Usage:
#   make          build all three versions
#   make plot     build, run the benchmarks and draw the graphs
#   make clean    remove executables and generated results

CC      = gcc
CFLAGS  = -O2 -Wall -Wextra
LDFLAGS = -pthread

# Change these if your source files have different names
MUTEX_SRC  = pthreads.c
RWLOCK_SRC = pthreads_ii.c
ATOMIC_SRC = pthreads_iii.c

TARGETS = mutex rwlock atomic

.PHONY: all plot clean

all: $(TARGETS)

mutex: $(MUTEX_SRC)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

rwlock: $(RWLOCK_SRC)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

atomic: $(ATOMIC_SRC)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

plot: all
	python3 plot_1_2.py

clean:
	rm -f $(TARGETS) results_1_2.csv graph_1_2.png