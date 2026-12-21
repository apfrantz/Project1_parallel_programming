# make_plots.py - διαβάζει το raw_results.csv (από το run.sh) και φτιάχνει τα γραφήματα
# Χρήση: python3 make_plots.py        (χρειάζεται: pandas, matplotlib)
import pandas as pd
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

# ---------- Μέσος όρος των επαναλήψεων ----------
raw = pd.read_csv("raw_results.csv")
df = raw.groupby(["n", "p", "threads"], as_index=False).mean()
df["speedup"] = df["t_serial"] / df["t_parallel"]            # από τους μέσους χρόνους
df["verified"] = raw.groupby(["n", "p", "threads"])["verified"].min().values   # 1 = όλες OK
df.to_csv("results_avg.csv", index=False)

threads = int(df["threads"].iloc[0])
ps = sorted(df["p"].unique())
ns = sorted(df["n"].unique())

# ---------- Δικό μας στυλ ----------
BG       = "#fbf8f3"      # ζεστό υπόλευκο φόντο
INK      = "#2b2d42"      # σκούρο μπλε-γκρι για κείμενα
GRID     = "#e3ddd2"
P_COLORS = ["#ef476f", "#06a77d", "#7b5ea7"]       # ροζ-κόκκινο, πράσινο, βιολετί (ένα ανά p)
SERIAL   = "#3d5a80"                               # μπλε για σειριακό
PARALLEL = "#ee964b"                               # πορτοκαλί για παράλληλο

plt.rcParams.update({
    "figure.facecolor": BG, "axes.facecolor": BG, "savefig.facecolor": BG,
    "text.color": INK, "axes.labelcolor": INK, "xtick.color": INK, "ytick.color": INK,
    "axes.edgecolor": GRID, "axes.spines.top": False, "axes.spines.right": False,
    "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.8,
    "font.size": 10, "axes.titleweight": "bold", "axes.titlesize": 12,
})

# ======================================================================
# Σχήμα 1: Speedup ως προς n
# ======================================================================
fig, ax = plt.subplots(figsize=(7, 4.5))
ax.axhspan(0, 1, color="#ef476f", alpha=0.08)                  # περιοχή: πιο αργά από το σειριακό
ax.text(ns[-1], 0.25, "πιο αργά από το σειριακό", color="#c9334f", fontsize=9, ha="right", va="center")
ax.axhline(threads, color=INK, linestyle="--", linewidth=1.2)  # ιδανικό
ax.text(ns[-1], threads + 0.08, f"ιδανικό ({threads}x)", color=INK, fontsize=9, ha="right")
ax.axhline(1, color=INK, linewidth=0.8)

for p, c in zip(ps, P_COLORS):
    d = df[df["p"] == p].sort_values("n")
    ax.plot(d["n"], d["speedup"], marker="o", markersize=7, linewidth=2.4,
            color=c, markeredgecolor=BG, markeredgewidth=1.5, label=f"p = {p}")
ax.set_xscale("log", base=2)
ax.set_xticks(ns)
ax.set_xticklabels([str(n) for n in ns])
ax.minorticks_off()
ax.set_ylim(0, threads + 0.6)
ax.set_xlabel("n (διάσταση πίνακα n × n)")
ax.set_ylabel("Speedup = T_serial / T_parallel")
ax.set_title(f"Επιτάχυνση του παράλληλου αλγορίθμου ({threads} νήματα)", loc="left")
ax.legend(frameon=False, loc="center right")
fig.tight_layout()
fig.savefig("speedup.png", dpi=200)
plt.close(fig)

# ======================================================================
# Σχήμα 2: Χρόνοι σειριακού vs παράλληλου (στήλες, λογαριθμικός άξονας)
# ======================================================================
fig, axes = plt.subplots(1, len(ps), figsize=(4.2 * len(ps), 4.3), sharey=True)
if len(ps) == 1:
    axes = [axes]
x = np.arange(len(ns))
w = 0.38
for ax, p in zip(axes, ps):
    d = df[df["p"] == p].sort_values("n")
    ax.bar(x - w/2, d["t_serial"],   w, color=SERIAL,   label="σειριακός")
    ax.bar(x + w/2, d["t_parallel"], w, color=PARALLEL, label=f"παράλληλος ({threads} νήματα)")
    ax.set_yscale("log")
    ax.set_xticks(x)
    ax.set_xticklabels([str(n) for n in ns])
    ax.set_xlabel("n")
    ax.set_title(f"p = {p}", loc="left")
    ax.grid(axis="x", visible=False)
axes[0].set_ylabel("Χρόνος εκτέλεσης (s, λογαριθμική κλίμακα)")
axes[0].legend(frameon=False, loc="upper left")
fig.tight_layout()
fig.savefig("times.png", dpi=200)
plt.close(fig)

# ======================================================================
# Σχήμα 3: Heatmap του speedup (n × p)
# ======================================================================
table = df.pivot(index="p", columns="n", values="speedup").loc[ps, ns]
fig, ax = plt.subplots(figsize=(6.2, 3.2))
im = ax.imshow(table.values, cmap="PuBuGn", vmin=0, vmax=threads, aspect="auto")
ax.set_xticks(range(len(ns)))
ax.set_xticklabels([str(n) for n in ns])
ax.set_yticks(range(len(ps)))
ax.set_yticklabels([f"p = {p}" for p in ps])
ax.grid(False)
for s in ax.spines.values():
    s.set_visible(False)
for i in range(len(ps)):
    for j in range(len(ns)):
        v = table.values[i, j]
        ax.text(j, i, f"{v:.2f}", ha="center", va="center",
                color="white" if v > threads * 0.5 else INK, fontsize=10, fontweight="bold")
ax.set_xlabel("n")
ax.set_title("Speedup ανά (n, p)", loc="left")
cb = fig.colorbar(im, ax=ax, fraction=0.04, pad=0.03)
cb.outline.set_visible(False)
fig.tight_layout()
fig.savefig("heatmap.png", dpi=200)
plt.close(fig)

# ---------- Πίνακας στην οθόνη ----------
print(df.to_string(index=False))
print("\nΑποθηκεύτηκαν: results_avg.csv, speedup.png, times.png, heatmap.png")
