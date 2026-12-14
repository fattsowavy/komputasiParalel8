/*
 * Parallel Numerical Integration - Trapezoidal Rule (Serial vs OpenMP)
 * Tugas Besar Komputasi Paralel
 *
 * Build : gcc -O2 -falign-loops=64 -fopenmp -o integrate src/integrate.c -lm
 * Usage : integrate --func 1 --n 100000000 --threads 8 --variant reduction
 *                   [--schedule static|dynamic|guided] [--chunk 0]
 *                   [--warmup 1] [--runs 5] [--header]
 *
 * Variants:
 *   serial         baseline tanpa OpenMP
 *   reduction      #pragma omp parallel for reduction(+:sum) schedule(runtime)
 *   manual         interval dibagi manual per thread [a_k, b_k], lalu reduction
 *   critical       sum += f(x) di dalam #pragma omp critical (demo sinkronisasi mahal)
 *   atomic         sum += f(x) dengan #pragma omp atomic
 *   partial_nopad  array partial[tid] tanpa padding (rawan false sharing)
 *   partial_pad    array partial[tid] dengan padding 64 byte (bebas false sharing)
 *   race           sum += f(x) TANPA proteksi (demo race condition, hasil salah)
 *
 * Output: satu baris CSV per run resmi:
 *   func,variant,schedule,chunk,n,threads,run,time_s,result,abs_error
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ------------------------- fungsi uji ------------------------- */
static double f1(double x) { return 4.0 / (1.0 + x * x); } /* [0,1]  -> pi    */
static double f2(double x) { return sin(x); }              /* [0,pi] -> 2     */
static double f3(double x) { return exp(x); }              /* [0,1]  -> e - 1 */
static double f4(double x) { return x * x; }               /* [0,3]  -> 9     */

typedef double (*func_t)(double);
typedef struct {
    func_t f;
    double a, b, exact;
    const char *name;
} problem_t;

static problem_t get_problem(int id) {
    switch (id) {
    case 2: return (problem_t){f2, 0.0, M_PI, 2.0, "sin(x)"};
    case 3: return (problem_t){f3, 0.0, 1.0, M_E - 1.0, "exp(x)"};
    case 4: return (problem_t){f4, 0.0, 3.0, 9.0, "x^2"};
    default: return (problem_t){f1, 0.0, 1.0, M_PI, "4/(1+x^2)"};
    }
}

/* ------------------------- implementasi ------------------------- */
#define CACHE_LINE 64
typedef struct { double v; char pad[CACHE_LINE - sizeof(double)]; } padded_double;

static double trap_serial(problem_t p, long n) {
    double h = (p.b - p.a) / n, sum = 0.0;
    for (long i = 1; i < n; i++) sum += p.f(p.a + i * h);
    return h * (0.5 * (p.f(p.a) + p.f(p.b)) + sum);
}

static double trap_reduction(problem_t p, long n) {
    double h = (p.b - p.a) / n, sum = 0.0;
#pragma omp parallel for reduction(+ : sum) schedule(runtime)
    for (long i = 1; i < n; i++) sum += p.f(p.a + i * h);
    return h * (0.5 * (p.f(p.a) + p.f(p.b)) + sum);
}

/* Setiap thread mendapat sub-interval kontigu [a_k, b_k] (dekomposisi domain manual). */
static double trap_manual(problem_t p, long n) {
    double h = (p.b - p.a) / n, total = 0.0;
#pragma omp parallel reduction(+ : total)
    {
        int t = omp_get_thread_num(), T = omp_get_num_threads();
        long chunk = n / T, rem = n % T;
        long lo = t * chunk + (t < rem ? t : rem);   /* indeks trapesium awal */
        long cnt = chunk + (t < rem ? 1 : 0);        /* jumlah trapesium      */
        double ak = p.a + lo * h, bk = ak + cnt * h;
        double local = 0.5 * (p.f(ak) + p.f(bk));
        for (long i = 1; i < cnt; i++) local += p.f(ak + i * h);
        total = local * h;
    }
    return total;
}

static double trap_critical(problem_t p, long n) {
    double h = (p.b - p.a) / n, sum = 0.0;
#pragma omp parallel for
    for (long i = 1; i < n; i++) {
        double y = p.f(p.a + i * h);
#pragma omp critical
        sum += y;
    }
    return h * (0.5 * (p.f(p.a) + p.f(p.b)) + sum);
}

static double trap_atomic(problem_t p, long n) {
    double h = (p.b - p.a) / n, sum = 0.0;
#pragma omp parallel for
    for (long i = 1; i < n; i++) {
        double y = p.f(p.a + i * h);
#pragma omp atomic
        sum += y;
    }
    return h * (0.5 * (p.f(p.a) + p.f(p.b)) + sum);
}

static double trap_partial(problem_t p, long n, int padded) {
    double h = (p.b - p.a) / n, sum = 0.0;
    int T = omp_get_max_threads();
    double *raw = calloc(T, sizeof(double));
    padded_double *pad = calloc(T, sizeof(padded_double));
#pragma omp parallel
    {
        int t = omp_get_thread_num();
#pragma omp for schedule(static)
        for (long i = 1; i < n; i++) {
            /* tulis ke memori bersama di setiap iterasi -> efek false sharing terlihat */
            if (padded) pad[t].v += p.f(p.a + i * h);
            else        raw[t]   += p.f(p.a + i * h);
        }
    }
    for (int t = 0; t < T; t++) sum += padded ? pad[t].v : raw[t];
    free(raw); free(pad);
    return h * (0.5 * (p.f(p.a) + p.f(p.b)) + sum);
}

static double trap_race(problem_t p, long n) {
    double h = (p.b - p.a) / n;
    volatile double sum = 0.0; /* volatile agar compiler tidak menyembunyikan race */
#pragma omp parallel for
    for (long i = 1; i < n; i++) sum += p.f(p.a + i * h); /* SENGAJA tanpa proteksi */
    return h * (0.5 * (p.f(p.a) + p.f(p.b)) + sum);
}

static double run_variant(const char *v, problem_t p, long n) {
    if (!strcmp(v, "serial"))        return trap_serial(p, n);
    if (!strcmp(v, "reduction"))     return trap_reduction(p, n);
    if (!strcmp(v, "manual"))        return trap_manual(p, n);
    if (!strcmp(v, "critical"))      return trap_critical(p, n);
    if (!strcmp(v, "atomic"))        return trap_atomic(p, n);
    if (!strcmp(v, "partial_nopad")) return trap_partial(p, n, 0);
    if (!strcmp(v, "partial_pad"))   return trap_partial(p, n, 1);
    if (!strcmp(v, "race"))          return trap_race(p, n);
    fprintf(stderr, "variant tidak dikenal: %s\n", v);
    exit(1);
}

/* ------------------------- main ------------------------- */
int main(int argc, char **argv) {
    int func = 1, threads = omp_get_max_threads(), warmup = 1, runs = 5, chunk = 0, header = 0;
    long n = 100000000L;
    const char *variant = "reduction", *sched = "static";

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--func") && i + 1 < argc)          func = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--n") && i + 1 < argc)        n = atol(argv[++i]);
        else if (!strcmp(argv[i], "--threads") && i + 1 < argc)  threads = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--variant") && i + 1 < argc)  variant = argv[++i];
        else if (!strcmp(argv[i], "--schedule") && i + 1 < argc) sched = argv[++i];
        else if (!strcmp(argv[i], "--chunk") && i + 1 < argc)    chunk = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--warmup") && i + 1 < argc)   warmup = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--runs") && i + 1 < argc)     runs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--header"))                   header = 1;
    }
    if (!strcmp(variant, "serial")) threads = 1;
    omp_set_num_threads(threads);
    omp_sched_t kind = !strcmp(sched, "dynamic") ? omp_sched_dynamic
                     : !strcmp(sched, "guided")  ? omp_sched_guided : omp_sched_static;
    omp_set_schedule(kind, chunk);

    problem_t p = get_problem(func);
    if (header) printf("func,variant,schedule,chunk,n,threads,run,time_s,result,abs_error\n");

    for (int w = 0; w < warmup; w++) run_variant(variant, p, n);  /* warm-up, tidak dicatat */
    for (int r = 1; r <= runs; r++) {
        double t0 = omp_get_wtime();
        double res = run_variant(variant, p, n);
        double t1 = omp_get_wtime();
        printf("%d,%s,%s,%d,%ld,%d,%d,%.6f,%.15f,%.3e\n", func, variant, sched, chunk, n,
               threads, r, t1 - t0, res, fabs(res - p.exact));
        fflush(stdout);
    }
    return 0;
}
