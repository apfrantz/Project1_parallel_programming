#!/usr/bin/env python3
"""Askisi 1.3: benchmark serial vs. parallel analysis and draw the graphs.

Runs ./stats several times per array size, keeps the median times, checks
that every run reports matching results, writes results_1_3.csv and draws
graph_1_3.png (times on the left, speedup on the right).

Usage:  python3 plot_1_3.py          (run `make` first, or use `make plot`)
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
EXE = "./stats"
REPS = 5                                                # runs per size (median kept)
SIZES = [1_000, 10_000, 100_000, 1_000_000, 10_000_000]  # elements per array
# 100_000_000 also works but needs about 1.6 GB of memory for the 4 arrays
# ---------------------------------------------------------------------------

SERIAL_C, PARALLEL_C = "#257de0", "#f47230"
TEXT, TEXT2, GRID = "#1f1f1f", "#6b6b6b", "#e6e6e6"


def run_once(size):
    proc = subprocess.run([EXE, str(size)], capture_output=True, text=True)
    out = proc.stdout
    if proc.returncode != 0 or "match" not in out or "Error" in out + proc.stderr:
        print(f"WARNING: size {size}: results did not match or the program failed", file=sys.stderr)
    init = float(re.search(r"Initialization time:\s*([0-9.eE+-]+)", out).group(1))
    serial = float(re.search(r"Time of serial computation.*?:\s*([0-9.eE+-]+)", out).group(1))
    parallel = float(re.search(r"Thread computation time:\s*([0-9.eE+-]+)", out).group(1))
    return init, serial, parallel


def style(ax, title, xlabel, ylabel):
    ax.set_title(title, color=TEXT, fontsize=12, loc="left", pad=10)
    ax.set_xlabel(xlabel, color=TEXT2)
    ax.set_ylabel(ylabel, color=TEXT2)
    ax.set_xscale("log")
    ax.grid(True, which="major", color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color("#bdbdbd")
    ax.tick_params(colors=TEXT2)


def line(ax, xs, ys, color, label):
    ax.plot(xs, ys, color=color, linewidth=2, marker="o", markersize=6,
            markeredgecolor="white", markeredgewidth=1.5, label=label)


def main():
    rows, serial_t, parallel_t, speedup = [], [], [], []
    for n in SIZES:
        runs = [run_once(n) for _ in range(REPS)]
        init = statistics.median(r[0] for r in runs)
        s = statistics.median(r[1] for r in runs)
        p = statistics.median(r[2] for r in runs)
        sp = s / p if p > 0 else float("nan")
        serial_t.append(s)
        parallel_t.append(p)
        speedup.append(sp)
        rows.append([n, init, s, p, sp])
        print(f"size={n:<11d} init={init:.6f} s  serial={s:.6f} s  parallel={p:.6f} s  speedup={sp:.2f}")

    with open("results_1_3.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["elements_per_array", "init_time_s", "serial_time_s", "parallel_time_s", "speedup"])
        w.writerows(rows)

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(13, 5))

    line(ax1, SIZES, serial_t, SERIAL_C, "Serial")
    line(ax1, SIZES, parallel_t, PARALLEL_C, "Parallel (4 threads)")
    for ys, name in ((serial_t, "Serial"), (parallel_t, "Parallel")):
        ax1.annotate(name, (SIZES[-1], ys[-1]), xytext=(6, 0), textcoords="offset points",
                     va="center", fontsize=9, color=TEXT)
    style(ax1, "Analysis time vs. array size", "Elements per array (log scale)",
          "Time (seconds, median, log scale)")
    ax1.set_yscale("log")
    ax1.legend(frameon=False, loc="upper left", labelcolor=TEXT)
    ax1.margins(x=0.12)

    line(ax2, SIZES, speedup, SERIAL_C, "Speedup")
    ax2.axhline(1, color=TEXT2, linewidth=1, linestyle="--")
    ax2.annotate("1× (no speedup)", (SIZES[0], 1), xytext=(0, 5), textcoords="offset points",
                 fontsize=9, color=TEXT2)
    ax2.annotate(f"{speedup[-1]:.2f}×", (SIZES[-1], speedup[-1]), xytext=(6, 0),
                 textcoords="offset points", va="center", fontsize=9, color=TEXT)
    style(ax2, "Speedup (serial time / parallel time)", "Elements per array (log scale)", "Speedup")
    ax2.set_ylim(bottom=0)
    ax2.margins(x=0.12)

    fig.tight_layout()
    fig.savefig("graph_1_3.png", dpi=150)
    print("Saved results_1_3.csv and graph_1_3.png")


if __name__ == "__main__":
    main()