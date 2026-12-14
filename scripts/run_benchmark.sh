#!/usr/bin/env bash
# Benchmark Trapezoidal Rule serial vs OpenMP.
# Jalankan dari folder proyek:  bash scripts/run_benchmark.sh [1rq|pilot|full]
# 1rq   = skenario A-G (research question utama: pengaruh jumlah thread)
# sched = analisis Progress 4: static vs dynamic vs guided pada 1-20 thread
# Setiap konfigurasi: 1 warm-up + 5 run resmi, semua run dicatat ke CSV.
set -e
MODE=${1:-pilot}
BIN=./integrate.exe
mkdir -p results
gcc -O2 -falign-loops=64 -Wall -fopenmp -o $BIN src/integrate.c -lm

OUT=results/raw_${MODE}.csv
echo "func,variant,schedule,chunk,n,threads,run,time_s,result,abs_error" > $OUT
R="--warmup 1 --runs 5"
THREADS="1 2 4 8 14 20"   # 14 core fisik, 20 logical (i7-13650HX)

if [ "$MODE" = "sched" ]; then
  # Progress 4: apakah pembagian kerja dinamis mengurangi beban tidak seimbang (CPU hybrid)?
  $BIN --func 1 --variant serial --n 1000000000 $R >> $OUT
  # diselang-seling per jumlah thread agar gangguan sesaat mengenai ketiga schedule secara merata
  for t in $THREADS; do
    for s in static dynamic guided; do
      c=0; [ "$s" = "dynamic" ] && c=100000
      $BIN --func 1 --variant reduction --threads $t --n 1000000000 --schedule $s --chunk $c $R >> $OUT
    done
  done
  echo "Selesai -> $OUT"; exit 0
fi

if [ "$MODE" = "1rq" ]; then
  # A: serial baseline, B-G: OpenMP reduction 1/2/4/8/14/20 thread; n = 1e9, f(x) = 4/(1+x^2)
  $BIN --func 1 --variant serial --n 1000000000 $R >> $OUT
  for t in $THREADS; do $BIN --func 1 --variant reduction --threads $t --n 1000000000 $R >> $OUT; done
  echo "Selesai -> $OUT"; exit 0
fi

# Skenario A-E: strong scaling (n tetap)
NS="1000000000"
[ "$MODE" = "full" ] && NS="10000 1000000 100000000 1000000000"
for n in $NS; do
  $BIN --variant serial --n $n $R >> $OUT
  for t in $THREADS; do $BIN --variant reduction --threads $t --n $n $R >> $OUT; done
done

# Skenario F: mekanisme penggabungan hasil (n lebih kecil karena critical/atomic sangat lambat)
for v in reduction manual atomic critical partial_nopad partial_pad race; do
  $BIN --variant $v --threads 8 --n 10000000 $R >> $OUT
done

if [ "$MODE" = "full" ]; then
  # Skenario G: schedule
  for s in static dynamic guided; do
    for c in 0 1000 100000; do
      $BIN --variant reduction --threads 14 --n 1000000000 --schedule $s --chunk $c $R >> $OUT
    done
  done
  # Skenario H: weak scaling (n per thread = 1e8)
  for t in $THREADS; do
    $BIN --variant reduction --threads $t --n $((t * 100000000)) $R >> $OUT
  done
  # Skenario I: fungsi uji lain + akurasi vs n
  for f in 1 2 3 4; do
    for n in 10 100 1000 10000 100000 1000000; do
      $BIN --func $f --variant serial --n $n --warmup 0 --runs 1 >> $OUT
    done
  done
fi
echo "Selesai -> $OUT"
