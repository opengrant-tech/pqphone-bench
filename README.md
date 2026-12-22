# pqphone-bench

**Post-quantum ML-DSA-44 measured on a $150 Android phone.**

Solana puts ML-DSA-44 (NIST FIPS 204) signatures on mainnet by March 2027 (TransactionV2). Every
published benchmark so far runs on Xeon servers. This repo measures the same operation — sign and
verify — on the hardware most users actually hold: a Motorola G40 Fusion (Snapdragon 732G).

> Page: <https://www.opengrant.tech/pqphone>

## Device

| | |
|---|---|
| device | Motorola moto g(40) fusion · sm6150 · Android 12 · 6 GB |
| cpu | 2× Cortex-A76 @ 2.30 GHz (big) · 6× Cortex-A55 @ 1.80 GHz (little) |
| compiler | gcc 16.2.0 (Debian, aarch64) `-O2` — reference C, no assembly |
| setup | `sched_setaffinity` to cpu6 (big) or cpu0 (little), governor `performance` |
| timer | `clock_gettime(CLOCK_MONOTONIC)`, per operation |

## Results — ML-DSA-44 (Dilithium2 reference C, FIPS 204), 200 B message

| op | big core 2.3 GHz (median) | little core 1.8 GHz (median) | ops/s (big) |
|---|---:|---:|---:|
| keygen | 126.3 µs | 393.2 µs | 7,867 |
| sign | 466.2 µs | 1,732.2 µs | 1,689 |
| verify | 142.1 µs | 465.5 µs | 6,973 |

- sizes: pk 1,312 B · sk 2,560 B · signature 2,420 B
- sign mean 592 µs, p95 1,363 µs, min 246 µs — Dilithium signing uses rejection sampling, so the
  latency is a distribution; report the median and the tail, not a single number.
- n = 2,000 sign / 5,000 verify / 300 keygen (big); 1,000 / 3,000 / 200 (little); 20 warmup ops.

## Ed25519 baseline (orlp/ed25519 reference C, same phone, big core)

| op | median | ops/s |
|---|---:|---:|
| keygen | 44.2 µs | 22,372 |
| sign | 47.2 µs | 20,888 |
| verify | 151.4 µs | 6,546 |

On this device the ML-DSA-44 reference verifier (142 µs) is faster than this ed25519 reference
verifier (151 µs). Signing is ~10× slower — that is the real price of post-quantum.

## 60 s sustained sign load (big core)

`results/sustain_big.txt` — one line per second: `sec, ops, mean_us, temp_mC, elapsed`.

- 1,743–1,875 signs/s (mean 1,810); 108,611 signatures in 60 s
- SoC temperature 35.7 → peak 46.1 °C
- mean sign time 552 µs at second 1 → 573 µs at second 60 (no throttle)

## Xeon vs. phone (verify, single core)

| implementation | verify | vs. this phone |
|---|---:|---:|
| `fd_mldsa44` (AVX-512, nykdotdev) | 16.65 µs | 8.5× faster |
| `agave-pq` ml-dsa 0.1.3 (Xeon) | 92.8 µs | 1.5× faster |
| this phone — reference C @ A76 2.3 GHz | 142.1 µs | — |

## What it means

- **Wallet UX is fine.** One PQ signature is 0.47 ms median. A tap-to-sign flow is unaffected.
- **A 50 ms slot has ~100× headroom** for one phone-signed transaction per wallet.
- **Validators are the question**, not phones: verify on an A76 reference implementation at 142 µs
  (6,973/s per core) is the budget to compare against the 50 ms / 3-proposer proposals.

## Reproduce

```sh
git clone https://github.com/pq-crystals/dilithium && cd dilithium/ref
cp ../../bench_dilithium.c .
gcc -O2 -DDILITHIUM_MODE=2 -I. bench_dilithium.c sign.c ntt.c poly.c polyvec.c reduce.c \
    rounding.c packing.c fips202.c symmetric-shake.c randombytes.c -o bench_mldsa44
./bench_mldsa44 6 2000 5000 300     # cpu6 = big core
./bench_mldsa44 0 1000 3000 200     # cpu0 = little core
```

Ed25519 baseline: `bench_ed25519.c` against `orlp/ed25519` `src/*.c`.
Sustained run: `bench_sustain.c` (same sources as `bench_dilithium.c`):

```sh
gcc -O2 -DDILITHIUM_MODE=2 -I. bench_sustain.c sign.c ntt.c poly.c polyvec.c reduce.c \
    rounding.c packing.c fips202.c symmetric-shake.c randombytes.c -o bench_sustain
./bench_sustain 6 60 /sys/class/thermal/thermal_zone18/temp
```

Run as root (or in a chroot) so you can write `scaling_governor = performance` and pin cores:

```sh
for c in /sys/devices/system/cpu/cpu[0-9]; do echo performance > $c/cpufreq/scaling_governor; done
```

## Repo layout

```
bench_dilithium.c     ML-DSA-44 keygen/sign/verify (pq-crystals/dilithium ref)
bench_ed25519.c       ed25519 baseline (orlp/ed25519 ref)
bench_sustain.c       60 s sustained sign load + thermal sampling
results/sustain_big.txt   raw per-second data
```

## References

- NIST FIPS 204 — Module-Lattice-Based Digital Signature Standard (ML-DSA), Aug 2024
- Solana post-quantum: ML-DSA-44, TransactionV2, SIMD-0759 / SIMD-0784
- Xeon numbers: @nykdotdev, 21 Dec 2026

## License

MIT — see [LICENSE](LICENSE).
