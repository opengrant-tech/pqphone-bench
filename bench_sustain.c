// Sustained ML-DSA-44 sign load — per-second throughput + CPU thermal zone temp.
// Build: same sources as bench_dilithium.c plus this file.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sched.h>
#include <stdlib.h>
#include "api.h"
#include "params.h"

static double now_us(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3; }
static long read_temp(const char *path) { long t = -1; FILE *f = fopen(path, "r"); if (f) { if (fscanf(f, "%ld", &t) != 1) t = -1; fclose(f); } return t; }

int main(int argc, char **argv) {
    int cpu = argc > 1 ? atoi(argv[1]) : 6;
    int secs = argc > 2 ? atoi(argv[2]) : 60;
    const char *tempf = argc > 3 ? argv[3] : "/sys/class/thermal/thermal_zone18/temp";
    cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set)) perror("affinity");
    uint8_t pk[pqcrystals_dilithium2_PUBLICKEYBYTES], sk[pqcrystals_dilithium2_SECRETKEYBYTES], sig[pqcrystals_dilithium2_BYTES];
    uint8_t msg[200]; memset(msg, 0x42, sizeof(msg)); size_t siglen;
    pqcrystals_dilithium2_ref_keypair(pk, sk);
    for (int i = 0; i < 20; i++) pqcrystals_dilithium2_ref_signature(sig, &siglen, msg, sizeof(msg), NULL, 0, sk);
    double t_start = now_us();
    for (int s = 0; s < secs; s++) {
        double until = now_us() + 1e6; int n = 0; double acc = 0;
        while (now_us() < until) { double a = now_us(); pqcrystals_dilithium2_ref_signature(sig, &siglen, msg, sizeof(msg), NULL, 0, sk); acc += now_us() - a; n++; }
        long temp = read_temp(tempf);
        printf("sec %d ops %d mean_us %.1f temp_mC %ld elapsed %.1f\n", s + 1, n, n ? acc / n : 0, temp, (now_us() - t_start) / 1e6);
        fflush(stdout);
    }
    return 0;
}
