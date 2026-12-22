// Phone PQ bench — ML-DSA-44 (Dilithium2 ref) sign/verify/keygen timing.
// Build: gcc -O2 -DDILITHIUM_MODE=2 -I. bench_dilithium.c sign.c ntt.c poly.c polyvec.c \
//        reduce.c rounding.c packing.c fips202.c symmetric-shake.c randombytes.c -o bench_mldsa44
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sched.h>
#include <stdlib.h>
#include "api.h"
#include "params.h"

static double now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3;
}

static int cmp_d(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static void stats(const char *name, double *v, int n, int ops) {
    qsort(v, n, sizeof(double), cmp_d);
    double sum = 0;
    for (int i = 0; i < n; i++) sum += v[i];
    printf("%-8s n=%d mean=%.1f us  median=%.1f us  p95=%.1f us  min=%.1f us  ops/s=%.0f\n",
           name, n, sum / n, v[n / 2], v[(int)(n * 0.95)], v[0], 1e6 / (sum / n));
}

int main(int argc, char **argv) {
    int cpu = argc > 1 ? atoi(argv[1]) : -1;
    if (cpu >= 0) {
        cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu, &set);
        if (sched_setaffinity(0, sizeof(set), &set) != 0) perror("affinity");
    }
    int N_SIGN = argc > 2 ? atoi(argv[2]) : 2000;
    int N_VERIFY = argc > 3 ? atoi(argv[3]) : 5000;
    int N_KG = argc > 4 ? atoi(argv[4]) : 300;

    uint8_t pk[pqcrystals_dilithium2_PUBLICKEYBYTES];
    uint8_t sk[pqcrystals_dilithium2_SECRETKEYBYTES];
    uint8_t sig[pqcrystals_dilithium2_BYTES];
    size_t siglen;
    uint8_t msg[200]; memset(msg, 0x42, sizeof(msg));

    // warmup
    for (int i = 0; i < 20; i++) { pqcrystals_dilithium2_ref_keypair(pk, sk); pqcrystals_dilithium2_ref_signature(sig, &siglen, msg, sizeof(msg), NULL, 0, sk); pqcrystals_dilithium2_ref_verify(sig, siglen, msg, sizeof(msg), NULL, 0, pk); }

    double *t = malloc(sizeof(double) * (N_SIGN > N_VERIFY ? N_SIGN : N_VERIFY));
    pqcrystals_dilithium2_ref_keypair(pk, sk);

    for (int i = 0; i < N_KG; i++) { double a = now_us(); pqcrystals_dilithium2_ref_keypair(pk, sk); t[i] = now_us() - a; }
    stats("keygen", t, N_KG, 1);

    for (int i = 0; i < N_SIGN; i++) { double a = now_us(); pqcrystals_dilithium2_ref_signature(sig, &siglen, msg, sizeof(msg), NULL, 0, sk); t[i] = now_us() - a; }
    stats("sign", t, N_SIGN, 1);

    double a = now_us(); pqcrystals_dilithium2_ref_signature(sig, &siglen, msg, sizeof(msg), NULL, 0, sk); double one = now_us() - a;
    (void)one;
    for (int i = 0; i < N_VERIFY; i++) { double b = now_us(); int r = pqcrystals_dilithium2_ref_verify(sig, siglen, msg, sizeof(msg), NULL, 0, pk); t[i] = now_us() - b; if (r != 0) { printf("VERIFY FAILED\n"); return 1; } }
    stats("verify", t, N_VERIFY, 1);

    printf("sizes: pk=%d sk=%d sig=%zu\n", pqcrystals_dilithium2_PUBLICKEYBYTES, pqcrystals_dilithium2_SECRETKEYBYTES, siglen);
    return 0;
}
