// Ed25519 baseline bench (orlp/ed25519 reference C, 64-bit path).
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sched.h>
#include <stdlib.h>
#include "ed25519.h"

static double now_us(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3; }
static int cmp_d(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static void stats(const char *name, double *v, int n, int ops) {
    qsort(v, n, sizeof(double), cmp_d); double sum = 0; for (int i = 0; i < n; i++) sum += v[i];
    printf("%-8s n=%d mean=%.1f us  median=%.1f us  p95=%.1f us  min=%.1f us  ops/s=%.0f\n", name, n, sum / n, v[n / 2], v[(int)(n * .95)], v[0], 1e6 / (sum / n));
}
int main(int argc, char **argv) {
    int cpu = argc > 1 ? atoi(argv[1]) : -1;
    if (cpu >= 0) { cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu, &set); if (sched_setaffinity(0, sizeof(set), &set)) perror("affinity"); }
    int N = argc > 2 ? atoi(argv[2]) : 20000;
    unsigned char seed[32] = {1, 2, 3}, pk[32], sk[64], sig[64], msg[200];
    memset(msg, 0x42, sizeof(msg));
    double *t = malloc(sizeof(double) * N);
    for (int i = 0; i < 5; i++) { ed25519_create_keypair(pk, sk, seed); ed25519_sign(sig, msg, sizeof(msg), pk, sk); ed25519_verify(sig, msg, sizeof(msg), pk); }
    for (int i = 0; i < 1000; i++) { double a = now_us(); ed25519_create_keypair(pk, sk, seed); t[i] = now_us() - a; }
    stats("keygen", t, 1000, 1);
    for (int i = 0; i < N; i++) { double a = now_us(); ed25519_sign(sig, msg, sizeof(msg), pk, sk); t[i] = now_us() - a; }
    stats("sign", t, N, 1);
    for (int i = 0; i < N; i++) { double a = now_us(); int r = ed25519_verify(sig, msg, sizeof(msg), pk); t[i] = now_us() - a; if (r != 1) { printf("verify fail\n"); return 1; } }
    stats("verify", t, N, 1);
    return 0;
}
