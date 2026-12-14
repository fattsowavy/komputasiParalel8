#!/usr/bin/env bash
# Benchmark Trapezoidal Rule serial vs OpenMP.
# Jalankan dari folder proyek:  bash scripts/run_benchmark.sh [1rq|sched]
#   1rq   = research question utama: serial + OpenMP reduction 1-20 thread   (Progress 3)
#   sched = analisis: static vs dynamic vs guided pada 1-20 thread           (Progress 4)
# Setiap konfigurasi: 1 warm-up + 5 run resmi, semua run dicatat ke results/raw_<mode>.csv
set -e
MODE=${1:-1rq}
BIN=./integrate.exe
N=1000000000                 # n = 10^9 trapesium, f(x) = 4/(1+x^2) di [0,1] -> pi
THREADS="1 2 4 8 14 20"      # 14 = core fisik, 20 = thread logical (i7-13650HX)
R="--warmup 1 --runs 5"

if [ "$MODE" != "1rq" ] && [ "$MODE" != "sched" ]; then
  echo "Mode tidak dikenal: $MODE (pilih 1rq atau sched)"; exit 1
fi

mkdir -p results
gcc -O2 -falign-loops=64 -Wall -fopenmp -o $BIN src/integrate.c -lm

OUT=results/raw_${MODE}.csv
echo "func,variant,schedule,chunk,n,threads,run,time_s,result,abs_error" > $OUT

# baseline serial (dipakai kedua mode)
$BIN --variant serial --n $N $R >> $OUT

if [ "$MODE" = "1rq" ]; then
  for t in $THREADS; do
    $BIN --variant reduction --threads $t --n $N $R >> $OUT
  done
else
  # diselang-seling per jumlah thread agar gangguan sesaat mengenai ketiga schedule secara merata
  for t in $THREADS; do
    for s in static dynamic guided; do
      c=0; [ "$s" = "dynamic" ] && c=100000
      $BIN --variant reduction --threads $t --n $N --schedule $s --chunk $c $R >> $OUT
    done
  done
fi
echo "Selesai -> $OUT"
