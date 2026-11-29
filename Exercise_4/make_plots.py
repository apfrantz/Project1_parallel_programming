# make_plots.py (1.4) - διαβάζει το raw_results.csv και φτιάχνει τα γραφήματα
# Χρήση: python3 make_plots.py        (χρειάζεται: pandas, matplotlib)
import pandas as pd
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

# ---------- Μέσος όρος των επαναλήψεων ----------
raw = pd.read_csv("raw_results.csv")
df = raw.groupby(["experiment", "variant", "lock", "accounts", "trans", "pct"], as_index=False).agg(
    time=("time", "mean"), correct=("correct", "min"))
df.to_csv("results_avg.csv", index=False)

names = {1: "coarse mutex", 2: "coarse rwlock", 3: "fine mutex", 4: "fine rwlock"}
COLORS = {1: "#3d5a80", 2: "#ef476f", 3: "#06a77d", 4: "#ee964b"}
MARKERS = {1: "o", 2: "s", 3: "^", 4: "D"}

# ---------- Στυλ ----------
BG, INK, GRID = "#fbf8f3", "#2b2d42", "#e3ddd2"
plt.rcParams.update({
    "figure.facecolor": BG, "axes.facecolor": BG, "savefig.facecolor": BG,
    "text.color": INK, "axes.labelcolor": INK, "xtick.color": INK, "ytick.color": INK,
    "axes.edgecolor": GRID, "axes.spines.top": False, "axes.spines.right": False,
    "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.8,
    "font.size": 10, "axes.titleweight": "bold", "axes.titlesize": 11,
})

def draw(ax, data, xcol, logx):
    for lock in (1, 2, 3, 4):
        d = data[data["lock"] == lock].sort_values(xcol)
        ax.plot(d[xcol], d["time"], marker=MARKERS[lock], linewidth=2.2, markersize=7,
                color=COLORS[lock], markeredgecolor=BG, markeredgewidth=1.2, label=names[lock])
    if logx:
        ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xticks(sorted(data[xcol].unique()))
    ax.set_xticklabels([f"{int(v):,}".replace(",", ".") for v in sorted(data[xcol].unique())], fontsize=8)
    ax.minorticks_off()

# ======================================================================
# Επίδραση των τριών παραμέτρων (4 νήματα)
# ======================================================================
fig, axes = plt.subplots(1, 3, figsize=(14, 4.3))
draw(axes[0], df[(df["experiment"] == "accounts")], "accounts", True)
axes[0].set_xlabel("αριθμός λογαριασμών")
axes[0].set_title("Μέγεθος πίνακα", loc="left")
axes[0].set_ylabel("Χρόνος εκτέλεσης (s, λογαριθμική κλίμακα)")

draw(axes[1], df[(df["experiment"] == "trans")], "trans", True)
axes[1].set_xlabel("συναλλαγές ανά νήμα")
axes[1].set_title("Αριθμός συναλλαγών", loc="left")

draw(axes[2], df[(df["experiment"] == "pct")], "pct", False)
axes[2].set_xlabel("ποσοστό ερωτήσεων υπολοίπου (%)")
axes[2].set_title("Αναλογία υπολοίπων / μεταφορών", loc="left")
axes[0].legend(frameon=False, fontsize=9)
fig.tight_layout()
fig.savefig("parameters.png", dpi=200)
plt.close(fig)

print(df.to_string(index=False))
print("\nΑποθηκεύτηκαν: results_avg.csv, parameters.png")
