#!/usr/bin/env python3
"""Askisi 1.2: benchmark mutex / rwlock / atomic and draw the graphs.

Runs each program several times per configuration, keeps the median time,
checks that the computed value always equals the expected one, writes
results_1_2.csv and draws graph_1_2.png.

Usage:  python3 plot_1_2.py          (run `make` first, or use `make plot`)
"""
import csv
import re
import statistics
import subprocess
import sys

import matplotlib
matplotlib.use("Agg")  # no display needed (works over ssh)
import matplotlib.pyplot as plt

# ---- Settings (change freely) ---------------------------------------------
PROGRAMS = {"Mutex": "./mutex", "Read-write lock": "./rwlock", "Atomic": "./atomic"}
REPS = 5                                    # runs per configuration (median kept)
THREADS_SWEEP = [1, 2, 4, 8, 16]            # left graph: vary threads ...
FIXED_ITERATIONS = 1_000_000                # ... with this many iterations per thread
ITERATIONS_SWEEP = [10_000, 100_000, 1_000_000]  # right graph: vary iterations ...
# (10_000_000 also works, but the rwlock runs can take over a minute each)
FIXED_THREADS = 4                           # ... with this many threads
# ---------------------------------------------------------------------------

COLORS = {"Mutex": "#257de0", "Read-write lock": "#f47230", "Atomic": "#00b894"}
TEXT, TEXT2, GRID = "#1f1f1f", "#6b6b6b", "#e6e6e6"


def run_once(exe, threads, iterations):
    out = subprocess.run([exe, str(threads), str(iterations)],
                         capture_output=True, text=True, check=True).stdout
    expected = int(re.search(r"expected value:\s*(-?\d+)", out).group(1))
    computed = int(re.search(r"computed value:\s*(-?\d+)", out).group(1))
    if expected != computed:
        print(f"WARNING: {exe} {threads} {iterations}: computed {computed} != expected {expected}",
              file=sys.stderr)
    return float(re.search(r"time:\s*([0-9.eE+-]+)", out, re.IGNORECASE).group(1))


def median_time(exe, threads, iterations):
    return statistics.median(run_once(exe, threads, iterations) for _ in range(REPS))


def style(ax, title, xlabel):
    ax.set_title(title, color=TEXT, fontsize=12, loc="left", pad=10)
    ax.set_xlabel(xlabel, color=TEXT2)
    ax.set_ylabel("Time (seconds, median, log scale)", color=TEXT2)
    ax.set_yscale("log")
    ax.grid(True, which="major", color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color("#bdbdbd")
    ax.tick_params(colors=TEXT2)


def plot_series(ax, xs, results):
    for name, ys in results.items():
        ax.plot(xs, ys, color=COLORS[name], linewidth=2, marker="o", markersize=6,
                markeredgecolor="white", markeredgewidth=1.5, label=name)
        # direct label at the last point
        ax.annotate(name, (xs[-1], ys[-1]), xytext=(6, 0), textcoords="offset points",
                    va="center", fontsize=9, color=TEXT)


def main():
    rows = []
    by_threads = {name: [] for name in PROGRAMS}
    by_iters = {name: [] for name in PROGRAMS}

    for name, exe in PROGRAMS.items():
        for t in THREADS_SWEEP:
            tm = median_time(exe, t, FIXED_ITERATIONS)
            by_threads[name].append(tm)
            rows.append([name, t, FIXED_ITERATIONS, tm])
            print(f"{name:16s} threads={t:<3d} iterations={FIXED_ITERATIONS:<10d} {tm:.6f} s")
        for it in ITERATIONS_SWEEP:
            tm = median_time(exe, FIXED_THREADS, it)
            by_iters[name].append(tm)
            rows.append([name, FIXED_THREADS, it, tm])
            print(f"{name:16s} threads={FIXED_THREADS:<3d} iterations={it:<10d} {tm:.6f} s")

    with open("results_1_2.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["method", "threads", "iterations_per_thread", "median_time_s"])
        w.writerows(rows)

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(13, 5))
    plot_series(ax1, THREADS_SWEEP, by_threads)
    style(ax1, f"Time vs. number of threads ({FIXED_ITERATIONS:,} iterations per thread)",
          "Number of threads")
    ax1.set_xscale("log", base=2)
    ax1.set_xticks(THREADS_SWEEP)
    ax1.set_xticklabels([str(t) for t in THREADS_SWEEP])

    plot_series(ax2, ITERATIONS_SWEEP, by_iters)
    style(ax2, f"Time vs. iterations per thread ({FIXED_THREADS} threads)",
          "Iterations per thread (log scale)")
    ax2.set_xscale("log")

    for ax in (ax1, ax2):
        ax.legend(frameon=False, loc="upper left", labelcolor=TEXT)
        ax.margins(x=0.12)

    fig.tight_layout()
    fig.savefig("graph_1_2.png", dpi=150)
    print("Saved results_1_2.csv and graph_1_2.png")


if __name__ == "__main__":
    main()