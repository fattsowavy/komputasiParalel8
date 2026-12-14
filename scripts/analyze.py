"""Olah data mentah benchmark: rata-rata waktu, speedup, efisiensi, Karp-Flatt, dan grafik.
Pemakaian:  python scripts/analyze.py results/raw_1rq.csv
            python scripts/analyze.py results/raw_sched.csv
"""
import sys
import pandas as pd
import matplotlib.pyplot as plt

path = sys.argv[1] if len(sys.argv) > 1 else "results/raw_1rq.csv"
df = pd.read_csv(path)
df = df[df.variant.isin(["serial", "reduction"])]   # abaikan baris demo/varian lain
out = path.replace(".csv", "")

# --- Ringkasan: mean, median, std tiap konfigurasi ---
keys = ["variant", "schedule", "n", "threads"]
summ = (df.groupby(keys)
          .agg(mean_s=("time_s", "mean"), median_s=("time_s", "median"),
               std_s=("time_s", "std"), max_err=("abs_error", "max"))
          .reset_index())

# --- Speedup, efisiensi, Karp-Flatt (dibanding serial dengan n yang sama) ---
base = summ[summ.variant == "serial"].set_index("n")["mean_s"]
par = summ[(summ.variant == "reduction") & summ.n.isin(base.index)].copy()
par["speedup"] = par.n.map(base) / par.mean_s
par["efficiency"] = par.speedup / par.threads
p = par.threads
par["karp_flatt"] = ((1 / par.speedup) - (1 / p)) / (1 - 1 / p).where(p > 1)

summ.to_csv(out + "_summary.csv", index=False)
par.to_csv(out + "_scaling.csv", index=False)
print("Serial:", ", ".join(f"n={n:.0e}: {t:.3f} s" for n, t in base.items()))
print(par[["schedule", "threads", "mean_s", "speedup", "efficiency", "karp_flatt"]]
      .to_string(index=False, float_format=lambda v: f"{v:.3f}"))

# --- Grafik: speedup (per schedule) + efisiensi ---
fig, ax = plt.subplots(1, 2, figsize=(10, 4))
for s, g in par.groupby("schedule"):
    g = g.sort_values("threads")
    ax[0].plot(g.threads, g.speedup, "o-", label=s)
    ax[1].plot(g.threads, g.efficiency, "o-", label=s)
tmax = par.threads.max()
ax[0].plot([1, tmax], [1, tmax], "--", color="gray", label="ideal (linear)")
ax[0].set(xlabel="Jumlah thread", ylabel="Speedup", title="Speedup")
ax[1].set(xlabel="Jumlah thread", ylabel="Efisiensi", ylim=(0, 1.2), title="Efisiensi")
ax[0].legend(); ax[1].legend()
fig.tight_layout()
fig.savefig(out + "_scaling.png", dpi=150)
print("Grafik ->", out + "_scaling.png")
