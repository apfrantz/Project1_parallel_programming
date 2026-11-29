CC=gcc
CFLAGS=-O2 -Wall -pthread
PROGS=barrier_pthread barrier_cond barrier_sense barrier_tree

all: $(PROGS)

barrier_pthread: Barrier_pthreads.c run_threads.h
	$(CC) $(CFLAGS) -o $@ $<

barrier_cond: Barrier_cond.c run_threads.h
	$(CC) $(CFLAGS) -o $@ $<

barrier_sense: Barrier_sence.c run_threads.h
	$(CC) $(CFLAGS) -o $@ $<

barrier_tree: Barrier_tree.c run_threads.h
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS)