![pqphone-bench — ML-DSA-44 on a $150 phone](docs/banner.svg)

# pqphone-bench

**Post-quantum ML-DSA-44 on a $150 phone — measured, not modeled.**

[![license](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![standard](https://img.shields.io/badge/FIPS%20204-ML--DSA--44-informational)](https://csrc.nist.gov/pubs/fips/204/final)
[![device](https://img.shields.io/badge/measured%20on-Snapdragon%20732G-e35d40)](#device)
[![raw data](https://img.shields.io/badge/raw%20data-results%2Fsustain__big.txt-lightgrey)](results/sustain_big.txt)
[![ci](https://github.com/opengrant-tech/pqphone-bench/actions/workflows/ci.yml/badge.svg)](https://github.com/opengrant-tech/pqphone-bench/actions/workflows/ci.yml)

Solana's post-quantum migration (ML-DSA-44 / NIST FIPS 204, TransactionV2, SIMD-0759 / SIMD-0784)
is coming — core developers target February 2027 for PQC signatures live on mainnet (@solana, Dec 2026). The benchmarks I could find all ran on server CPUs. This repo runs the same operation —
keygen, sign, verify — on the hardware most users actually hold: a Motorola G40 Fusion (Snapdragon
732G), single-threaded, pinned, governor fixed.

| | |
|---|---|
| **sign** (median) | **466 µs** · p95 1,363 µs |
| **verify** (median) | **142 µs** · 6,973/s on one A76 core |
| **sustained** (60 s) | **1,810 signs/s** · 35.7 → 46.1 °C · no throttle |

Live page: <https://www.opengrant.tech/pqphone>

![pqphone page](docs/screenshot.png)

---

## Headline

```
ML-DSA-44 on a 2.30 GHz Cortex-A76 (reference C, gcc -O2)

  keygen  126.3 µs
  sign    466.2 µs  median  (mean 592.2 · p95 1,363.3 · min 245.9)
  verify  142.1 µs

  → one post-quantum transaction signature:  0.47 ms
  → a 50 ms New Constellation slot:           ~100× headroom for one wallet tx
  → 60 s continuous signing:                  1,810 signs/s, no throttle
```

## Results — ML-DSA-44 (Dilithium2 reference C, FIPS 204), 200 B message

| op | big core 2.3 GHz (median) | little core 1.8 GHz (median) | ops/s (big) |
|---|---:|---:|---:|
| keygen | **126.3 µs** | 393.2 µs | 7,867 |
| sign | **466.2 µs** | 1,732.2 µs | 1,689 |
| verify | **142.1 µs** | 465.5 µs | 6,973 |

- sizes: pk 1,312 B · sk 2,560 B · signature 2,420 B
- sign mean 592 µs, p95 1,363 µs, min 246 µs — Dilithium signing uses rejection sampling, so the
  latency is a distribution. Report the median and the tail, not a single number.
- n = 2,000 sign / 5,000 verify / 300 keygen (big); 1,000 / 3,000 / 200 (little); 20 warmup ops.

### Run-to-run reproducibility — 5 independent runs

| op | median range | mean of medians | stdev | spread |
|---|---:|---:|---:|---:|
| keygen | 126.5 – 126.9 µs | 126.7 µs | 0.14 µs | ±0.1% |
| sign | 448.3 – 469.5 µs | 454.5 µs | 9.35 µs | ±2.1% |
| verify | 142.1 – 143.2 µs | 142.4 µs | 0.45 µs | ±0.3% |

Five consecutive runs of the same binary, same core (`cpu6`), governor `performance`, n = 2,000 sign /
5,000 verify / 300 keygen each: `results/runs.json`, raw output `results/runs.txt`. Verify and keygen
are stable to ~0.3%; the sign median moves ±2% because rejection sampling makes sign a distribution.
The headline table above is the first recorded run (sign 466.2 µs); across the 5-run set sign sits at
448–470 µs median.

## Ed25519 baseline (orlp/ed25519 reference C, same phone, big core)

| op | median | ops/s |
|---|---:|---:|
| keygen | 44.2 µs | 22,372 |
| sign | 47.2 µs | 20,888 |
| verify | 151.4 µs | 6,546 |

On this device the ML-DSA-44 reference verifier (142 µs) is faster than this ed25519 reference verifier
(151 µs). Signing is **~10× slower** — that is the real price of post-quantum.

## 60 s sustained sign load (big core)

![sustained 60 s](results/sustain_big.svg)

`results/sustain_big.txt` — one line per second: `sec ops mean_us temp_mC elapsed`.

- 1,743–1,875 signs/s (mean 1,810); **108,611 signatures** in 60 s
- SoC temperature 35.7 → peak 46.1 °C
- mean sign time 552 µs at second 1 → 573 µs at second 60 (no throttle)

## Xeon vs. phone — verify, one operation

![verify latency — phone vs Xeon](docs/xeon-gap.svg)

| implementation | verify | vs. this phone |
|---|---:|---:|
| `fd_mldsa44` (AVX-512, nykdotdev) | 16.65 µs | 8.5× faster |
| `agave-pq` ml-dsa 0.1.3 (Xeon) | 92.8 µs | 1.5× faster |
| `apfitzge/agave#23` two-stage recovery verify, SIMD-0782 (8 cores, p50) | 97.81 µs | 1.45× faster |
| this phone — reference C @ A76 2.3 GHz | 142.1 µs | — |

The SIMD-0782 recovery path (real FIPS 204 ML-DSA-44, 8 cores) is 97.81 µs p50 → 79,292 tx/s —
about **1.45× faster than this phone's single core**. Same order of magnitude: a phone is a
plausible verifier, which is what the 50 ms slot / 3-proposer debate needs.

Receipts (Dec 2026): [SIMD-0781](https://github.com/solana-foundation/solana-improvement-documents/pull/781) ·
[SIMD-0782](https://github.com/solana-foundation/solana-improvement-documents/pull/782) ·
[apfitzge/agave#22](https://github.com/apfitzge/agave/pull/22) ·
[apfitzge/agave#23](https://github.com/apfitzge/agave/pull/23) ·
[pq-key-registry#71](https://github.com/solana-program/pq-key-registry/pull/71).

## Device

| | |
|---|---|
| device | Motorola moto g(40) fusion · sm6150 · Android 12 · 6 GB |
| cpu | 2× Cortex-A76 @ 2.30 GHz (big) · 6× Cortex-A55 @ 1.80 GHz (little) |
| compiler | gcc 16.2.0 (Debian, aarch64) `-O2` — reference C, no assembly |
| setup | `sched_setaffinity` to cpu6 (big) or cpu0 (little); governor `performance` |
| timer | `clock_gettime(CLOCK_MONOTONIC)`, per operation |

Full methodology and caveats: [`docs/METHODOLOGY.md`](docs/METHODOLOGY.md).

## Reproduce

```sh
# deps (reference implementations)
git clone --depth 1 https://github.com/pq-crystals/dilithium
git clone --depth 1 https://github.com/orlp/ed25519

# ML-DSA-44 keygen/sign/verify
cd dilithium/ref && cp ../../bench_dilithium.c .
gcc -O2 -DDILITHIUM_MODE=2 -I. bench_dilithium.c sign.c ntt.c poly.c polyvec.c reduce.c \
    rounding.c packing.c fips202.c symmetric-shake.c randombytes.c -o bench_mldsa44
./bench_mldsa44 6 2000 5000 300     # cpu6 = big core
./bench_mldsa44 0 1000 3000 200     # cpu0 = little core

# ed25519 baseline
cd ../../ed25519 && cp ../bench_ed25519.c .
gcc -O2 -Isrc bench_ed25519.c src/*.c -o bench_ed25519

# 60 s sustained + thermal
cd ../dilithium/ref && cp ../../bench_sustain.c .
gcc -O2 -DDILITHIUM_MODE=2 -I. bench_sustain.c sign.c ntt.c poly.c polyvec.c reduce.c \
    rounding.c packing.c fips202.c symmetric-shake.c randombytes.c -o bench_sustain
./bench_sustain 6 60 /sys/class/thermal/thermal_zone18/temp
```

Pin the governor first (root / chroot) or the numbers wobble:

```sh
for c in /sys/devices/system/cpu/cpu[0-9]; do echo performance > $c/cpufreq/scaling_governor; done
```

Or just `make` — see the [Makefile](Makefile).

## What it means

- **Wallet UX is fine.** One PQ signature is 0.47 ms median. Tap-to-sign is unaffected.
- **A 50 ms slot has ~100× headroom** for one phone-signed transaction per wallet.
- **Validators are the open question**, not phones: 142 µs per verify on an A76 reference build
  (6,973/s per core) is the budget to put next to the 50 ms / 3-proposer proposals.

## Repo layout

```
bench_dilithium.c          ML-DSA-44 keygen/sign/verify (pq-crystals/dilithium ref)
bench_ed25519.c            ed25519 baseline (orlp/ed25519 ref)
bench_sustain.c            60 s sustained sign load + thermal sampling
results/results.json       all numbers, machine-readable
results/sustain_big.txt    raw per-second data
results/sustain_big.svg    chart (generated from the txt)
docs/METHODOLOGY.md        how the numbers were produced, and their limits
Makefile                   fetch deps, build, run
```

## References

- NIST FIPS 204 — Module-Lattice-Based Digital Signature Standard (ML-DSA), Aug 2024
- Solana post-quantum: ML-DSA-44, TransactionV2, SIMD-0759 / SIMD-0784
- Xeon numbers: @nykdotdev, 21 Dec 2026

## License

MIT — see [LICENSE](LICENSE). Independent work; not affiliated with Anza, Solana Foundation, or NIST.
