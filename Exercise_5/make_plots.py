# make_plots.py (1.5) - διαβάζει το raw_results.csv και φτιάχνει τα γραφήματα
# Χρήση: python3 make_plots.py        (χρειάζεται: pandas, matplotlib)
import pandas as pd
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

# ---------- Μέσος όρος των επαναλήψεων ----------
raw = pd.read_csv("raw_results.csv")
df = raw.groupby(["variant", "threads", "iterations"], as_index=False).agg(
    time=("time", "mean"), correct=("correct", "min"))
df["us_per_barrier"] = df["time"] / df["iterations"] * 1e6
df.to_csv("results_avg.csv", index=False)

order = ["pthread", "cond", "sense", "tree_r2", "tree_r4"]
labels = {"pthread": "pthread_barrier", "cond": "lock + condition variable",
          "sense": "sense-reversal", "tree_r2": "combining tree (radix 2)",
          "tree_r4": "combining tree (radix 4)"}
COLORS = {"pthread": "#3d5a80", "cond": "#ee964b", "sense": "#06a77d",
          "tree_r2": "#ef476f", "tree_r4": "#7b5ea7"}
MARKERS = {"pthread": "o", "cond": "s", "sense": "^", "tree_r2": "D", "tree_r4": "v"}
variants = [v for v in order if v in df["variant"].unique()]
threads = sorted(df["threads"].unique())
iters = sorted(df["iterations"].unique())

# ---------- Στυλ ----------
BG, INK, GRID = "#fbf8f3", "#2b2d42", "#e3ddd2"
plt.rcParams.update({
    "figure.facecolor": BG, "axes.facecolor": BG, "savefig.facecolor": BG,
    "text.color": INK, "axes.labelcolor": INK, "xtick.color": INK, "ytick.color": INK,
    "axes.edgecolor": GRID, "axes.spines.top": False, "axes.spines.right": False,
    "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.8,
    "font.size": 10, "axes.titleweight": "bold", "axes.titlesize": 12,
})

def fmt_iter(n):
    return {1000: "10³", 10000: "10⁴", 100000: "10⁵", 1000000: "10⁶"}.get(int(n), str(int(n)))

MAIN_IT = 10000 if 10000 in iters else iters[len(iters) // 2]   # αριθμός επαναλήψεων που έχουν όλα τα νήματα

# ======================================================================
# Σχήμα 1: κόστος ανά φράγμα ως προς τον αριθμό νημάτων
# ======================================================================
fig, ax = plt.subplots(figsize=(7.2, 4.5))
for v in variants:
    d = df[(df["variant"] == v) & (df["iterations"] == MAIN_IT)].sort_values("threads")
    ax.plot(d["threads"], d["us_per_barrier"], marker=MARKERS[v], linewidth=2.3, markersize=7,
            color=COLORS[v], markeredgecolor=BG, markeredgewidth=1.2, label=labels[v])
ax.set_xscale("log", base=2)
ax.set_yscale("log")
ax.set_xticks(threads)
ax.set_xticklabels([str(t) for t in threads])
ax.minorticks_off()
ax.set_xlabel("αριθμός νημάτων")
ax.set_ylabel("Χρόνος ανά φράγμα (μs, λογαριθμική κλίμακα)")
ax.set_title(f"Κόστος ενός φράγματος ({fmt_iter(MAIN_IT)} επαναλήψεις)", loc="left")
ax.legend(frameon=False, fontsize=9)
fig.tight_layout()
fig.savefig("barrier_cost.png", dpi=200)
plt.close(fig)

# ======================================================================
# Σχήμα 2: συνολικός χρόνος για 4 νήματα, ως προς τις επαναλήψεις
# ======================================================================
T4 = 4 if 4 in threads else threads[-1]
fig, ax = plt.subplots(figsize=(7.2, 4.5))
x = np.arange(len(iters))
w = 0.8 / len(variants)
for k, v in enumerate(variants):
    d = df[(df["variant"] == v) & (df["threads"] == T4)].set_index("iterations").reindex(iters)
    ax.bar(x + (k - (len(variants) - 1) / 2) * w, d["time"], w * 0.92, color=COLORS[v], label=labels[v])
ax.set_yscale("log")
ax.set_xticks(x)
ax.set_xticklabels([fmt_iter(i) for i in iters])
ax.set_xlabel("επαναλήψεις")
ax.set_ylabel("Συνολικός χρόνος (s, λογαριθμική κλίμακα)")
ax.set_title(f"Συνολικός χρόνος με {T4} νήματα", loc="left")
ax.grid(axis="x", visible=False)
ax.legend(frameon=False, fontsize=9)
fig.tight_layout()
fig.savefig("total_time.png", dpi=200)
plt.close(fig)

# ======================================================================
# Σχήμα 3: τι γίνεται όταν τα νήματα ξεπερνούν τους πυρήνες (4 vs 8 νήματα)
# ======================================================================
if 4 in threads and 8 in threads:
    fig, ax = plt.subplots(figsize=(7.2, 4.5))
    x = np.arange(len(variants))
    w = 0.38
    for k, (t, shade) in enumerate([(4, 1.0), (8, 0.55)]):
        vals = []
        for v in variants:
            d = df[(df["variant"] == v) & (df["threads"] == t) & (df["iterations"] == MAIN_IT)]
            vals.append(d["us_per_barrier"].iloc[0] if len(d) else np.nan)
        ax.bar(x + (k - 0.5) * w, vals, w * 0.92,
               color=[COLORS[v] for v in variants], alpha=shade,
               label=f"{t} νήματα", edgecolor=BG)
        for xi, val in zip(x, vals):
            if not np.isnan(val):
                ax.text(xi + (k - 0.5) * w, val, f"{t}", ha="center", va="bottom", fontsize=8, color=INK)
    ax.set_yscale("log")
    ax.set_xticks(x)
    ax.set_xticklabels([labels[v].replace(" (", "\n(").replace("lock + ", "lock +\n") for v in variants], fontsize=8)
    ax.set_ylabel("Χρόνος ανά φράγμα (μs, λογαριθμική κλίμακα)")
    ax.set_title(f"4 νήματα (έντονο) vs 8 νήματα (ανοιχτό) – {fmt_iter(MAIN_IT)} επαναλήψεις", loc="left")
    ax.grid(axis="x", visible=False)
    fig.tight_layout()
    fig.savefig("oversubscription.png", dpi=200)
    plt.close(fig)

print(df.to_string(index=False))
print("\nΑποθηκεύτηκαν: results_avg.csv, barrier_cost.png, total_time.png, oversubscription.png")
