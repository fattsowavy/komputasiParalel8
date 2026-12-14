# Kelompok 8 — Parallel Numerical Integration (Trapezoidal Rule + OpenMP)

Tugas Besar Komputasi Paralel. Program ini menghitung integral tentu dengan Trapezoidal Rule
dalam versi serial dan versi paralel OpenMP (reduction), lalu mengukur waktu, speedup, efisiensi, dan akurasinya.

## Struktur
```
src/integrate.c          program utama: serial, OpenMP reduction, demo race condition
scripts/run_benchmark.sh menjalankan pengujian -> results/raw_<mode>.csv
scripts/analyze.py       rata-rata waktu, speedup, efisiensi, Karp-Flatt, grafik
results/                 data mentah + grafik
demo.bat                 demo langsung untuk presentasi
```

## Compile & jalankan (MSYS2 MinGW-w64 / Git Bash)
```bash
gcc -O2 -falign-loops=64 -Wall -fopenmp -o integrate.exe src/integrate.c -lm
./integrate.exe --n 1000000000 --threads 8 --variant reduction --header
```

Argumen:
| Argumen | Nilai | Default |
|---|---|---|
| `--variant` | `serial` (1 core), `reduction` (OpenMP), `race` (tanpa reduction, hasil salah) | reduction |
| `--n` | jumlah subinterval / trapesium (maks ~2·10⁹) | 10⁸ |
| `--threads` | jumlah thread | semua |
| `--schedule` / `--chunk` | static/dynamic/guided, ukuran chunk (0 = default) | static, 0 |
| `--warmup` / `--runs` | jumlah warm-up dan run resmi | 1, 5 |
| `--func` | 1: 4/(1+x²) [0,1]=π · 2: sin x [0,π]=2 · 3: eˣ [0,1]=e−1 · 4: x² [0,3]=9 | 1 |
| `--header` | cetak baris judul kolom CSV | — |

Output CSV: `func,variant,schedule,chunk,n,threads,run,time_s,result,abs_error`

## Benchmark & analisis
```bash
bash scripts/run_benchmark.sh 1rq     # RQ utama: serial + reduction 1,2,4,8,14,20 thread (n=10^9) -> results/raw_1rq.csv
bash scripts/run_benchmark.sh sched   # analisis: static vs dynamic vs guided per jumlah thread -> results/raw_sched.csv
python scripts/analyze.py results/raw_1rq.csv
python scripts/analyze.py results/raw_sched.csv
```
`analyze.py` butuh Python dengan `pandas` dan `matplotlib`.
Tutup aplikasi latar (Spotify, Discord, game launcher, dll.) dan colok charger sebelum menjalankan.

Data di `results/`:
- `raw_1rq_sesi1.csv` — data resmi Progress 3 (dipakai di slide).
- `raw_1rq.csv` — pengujian ulang di hari lain (cek konsistensi).
- `raw_sched.csv` — perbandingan schedule (Progress 4).
- `raw_pilot*.csv`, `*_bising.csv`, `raw_core*.csv` — data uji coba awal / terganggu aplikasi latar (tidak dipakai di laporan).

## Demo & presentasi
- `demo.bat` — dobel-klik untuk demo langsung: serial, 4 thread, 20 thread, dan race condition.
- `Progress1-4_Parallel_Numerical_Integration.pptx` — laporan progress lengkap (Progress 1–4).
- `UAS_Parallel_Numerical_Integration.pptx` — presentasi akhir UAS + script pembicara di Notes.
