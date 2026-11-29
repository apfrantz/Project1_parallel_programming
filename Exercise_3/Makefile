# Makefile for Askisi 1.3
# Usage:
#   make          build the program
#   make plot     build, run the benchmarks and draw the graphs
#   make clean    remove the executable and generated results

CC      = gcc
CFLAGS  = -O2 -Wall -Wextra
LDFLAGS = -pthread

# Change this if your source file has a different name
SRC    = ask3_i.c
TARGET = stats

.PHONY: all plot clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

plot: all
	python3 plot_1_3.py

clean:
	rm -f $(TARGET) results_1_3.csv graph_1_3.png