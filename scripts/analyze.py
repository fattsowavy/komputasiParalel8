"""Ringkas data mentah benchmark + buat grafik.
Pemakaian:  python scripts/analyze.py results/raw_pilot.csv
"""
import sys
import pandas as pd
import matplotlib.pyplot as plt

path = sys.argv[1] if len(sys.argv) > 1 else "results/raw_pilot.csv"
df = pd.read_csv(path)
out = path.replace(".csv", "")

# --- Ringkasan: mean, median, std tiap konfigurasi ---
keys = ["func", "variant", "schedule", "chunk", "n", "threads"]
summ = (df.groupby(keys)
          .agg(mean_s=("time_s", "mean"), median_s=("time_s", "median"),
               std_s=("time_s", "std"), max_err=("abs_error", "max"))
          .reset_index())

# --- Speedup & efisiensi (strong scaling: func 1, schedule static default) ---
strong = summ[(summ.func == 1) & (summ.schedule == "static") & (summ.chunk == 0)
              & summ.variant.isin(["serial", "reduction"])].copy()
base = strong[strong.variant == "serial"].set_index("n")["mean_s"]
strong = strong[(strong.variant == "reduction") & strong.n.isin(base.index)]
strong["speedup"] = strong.apply(lambda r: base.get(r.n, float("nan")) / r.mean_s, axis=1)
strong["efficiency"] = strong.speedup / strong.threads
p = strong.threads
strong["karp_flatt"] = ((1 / strong.speedup) - (1 / p)) / (1 - 1 / p).where(p > 1)

summ.to_csv(out + "_summary.csv", index=False)
strong.to_csv(out + "_scaling.csv", index=False)
print(strong[["n", "threads", "mean_s", "speedup", "efficiency", "karp_flatt"]].to_string(index=False))

# --- Grafik ---
for n, g in strong.groupby("n"):
    fig, ax = plt.subplots(1, 2, figsize=(10, 4))
    ax[0].plot(g.threads, g.speedup, "o-", label="Terukur")
    ax[0].plot(g.threads, g.threads, "--", color="gray", label="Ideal (linear)")
    ax[0].set(xlabel="Jumlah thread", ylabel="Speedup", title=f"Speedup (n = {n:.0e})")
    ax[0].legend()
    ax[1].plot(g.threads, g.efficiency, "o-")
    ax[1].set(xlabel="Jumlah thread", ylabel="Efisiensi", ylim=(0, 1.2), title="Efisiensi")
    fig.tight_layout()
    fig.savefig(f"{out}_scaling_n{n}.png", dpi=150)

sync = summ[(summ.n == 10_000_000) & (summ.threads == 8)].sort_values("mean_s")
if not sync.empty:
    fig, ax = plt.subplots(figsize=(7, 4))
    ax.barh(sync.variant, sync.mean_s)
    ax.set(xscale="log", xlabel="Waktu rata-rata (s, skala log)",
           title="Mekanisme penggabungan hasil (8 thread, n = 1e7)")
    fig.tight_layout()
    fig.savefig(out + "_sync.png", dpi=150)
    print("\n", sync[["variant", "mean_s", "max_err"]].to_string(index=False))
