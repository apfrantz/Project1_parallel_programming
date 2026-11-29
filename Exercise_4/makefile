CC     = gcc
CFLAGS = -O2 -Wall -pthread

all: bank

bank: bank.c
	$(CC) $(CFLAGS) bank.c -o bank

plots: bank
	python3 make_plots.py

clean:
	rm -f bank

