# Kelompok 8 — Parallel Numerical Integration (Trapezoidal Rule + OpenMP)

Tugas Besar Komputasi Paralel. Program ini menghitung integral tentu dengan Trapezoidal Rule
dalam versi serial dan beberapa versi paralel OpenMP, lalu mengukur waktu, speedup, efisiensi, dan akurasinya.

## Struktur
```
src/integrate.c          program utama (serial + 7 varian OpenMP)
scripts/run_benchmark.sh menjalankan skenario pengujian -> results/raw_<mode>.csv
scripts/analyze.py       ringkasan (mean/median/std), speedup, efisiensi, Karp-Flatt, grafik
results/                 data mentah + grafik
```

## Compile & jalankan (MSYS2 MinGW-w64 / Git Bash)
```bash
gcc -O2 -falign-loops=64 -Wall -fopenmp -o integrate.exe src/integrate.c -lm
./integrate.exe --func 1 --n 1000000000 --threads 8 --variant reduction --header
```

Argumen:
| Argumen | Nilai | Default |
|---|---|---|
| `--func` | 1: 4/(1+x²) [0,1]=π · 2: sin x [0,π]=2 · 3: eˣ [0,1]=e−1 · 4: x² [0,3]=9 | 1 |
| `--n` | jumlah subinterval (maks ~2·10⁹) | 10⁸ |
| `--threads` | jumlah thread | semua |
| `--variant` | serial, reduction, manual, atomic, critical, partial_nopad, partial_pad, race | reduction |
| `--schedule` / `--chunk` | static/dynamic/guided, ukuran chunk (0 = default) | static, 0 |
| `--warmup` / `--runs` | jumlah warm-up dan run resmi | 1, 5 |

Output CSV: `func,variant,schedule,chunk,n,threads,run,time_s,result,abs_error`

## Benchmark & analisis
```bash
bash scripts/run_benchmark.sh pilot   # uji pendahuluan (cepat)
bash scripts/run_benchmark.sh full    # skenario A–H lengkap
python scripts/analyze.py results/raw_full.csv
```
`analyze.py` butuh Python dengan `pandas` dan `matplotlib`.

### Mode benchmark yang dipakai di laporan
```bash
bash scripts/run_benchmark.sh 1rq     # RQ utama: serial + reduction 1,2,4,8,14,20 thread (n=10^9) -> results/raw_1rq.csv
bash scripts/run_benchmark.sh sched   # Progress 4: static vs dynamic vs guided per jumlah thread -> results/raw_sched.csv
```
Tutup aplikasi latar (Spotify, Discord, game launcher, dll.) dan colok charger sebelum menjalankan.
`results/raw_1rq_sesi1.csv` = data resmi Progress 3; file `*_bising.csv` = data yang terganggu aplikasi latar (tidak dipakai).

## Demo & presentasi
- `demo.bat` — dobel-klik untuk demo langsung: serial, 4 thread, 20 thread, dan race condition.
- `Progress1-4_Parallel_Numerical_Integration.pptx` — laporan progress lengkap (Progress 1–4).
- `UAS_Parallel_Numerical_Integration.pptx` — presentasi akhir UAS + script pembicara di Notes (latar belakang → metode → hasil → kesimpulan → demo).
