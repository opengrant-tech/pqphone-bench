# Methodology

What was measured, how, and what the numbers cannot tell you.

## Hardware

| | |
|---|---|
| device | Motorola moto g(40) fusion (XT2163-2), Qualcomm SM6150 (Snapdragon 732G) |
| cpu | 2× Cortex-A76 @ 2.30 GHz (big) + 6× Cortex-A55 @ 1.80 GHz (little) |
| ram | 6 GB |
| os | Android 12 (kernel 4.14.190-perf+) |
| environment | Debian aarch64 chroot on the device (Kali), gcc 16.2.0 |

## Software

- **ML-DSA-44** — `pq-crystals/dilithium` reference C implementation (`ref/`), `DILITHIUM_MODE=2`
  (= ML-DSA-44 / Dilithium2: pk 1,312 B, sk 2,560 B, signature 2,420 B), FIPS 204 API
  (`*_signature` / `*_verify` with constant context).
- **Ed25519 baseline** — `orlp/ed25519` reference C implementation, 64-bit code path.
- Compiler: `gcc 16.2.0 -O2` (no `-march=native`, no assembly, no hand-written SIMD).
- Message: 200 zero-filled bytes (`0x42`) — a transaction-sized message. Message hashing cost is
  included in sign/verify, as it would be in a real transaction.

## Setup

1. `scaling_governor = performance` on all cores (otherwise schedutil can sit at 652 MHz and the same
   benchmark produces 2× variance between runs).
2. Pinned to a single core with `sched_setaffinity`:
   - `cpu6` = big core (Cortex-A76, 2.30 GHz)
   - `cpu0` = little core (Cortex-A55, 1.80 GHz)
3. Timer: `clock_gettime(CLOCK_MONOTONIC)` around each individual operation
   (~20–40 ns overhead per measurement).
4. 20 warmup operations before each run.

## Sample sizes

| | big core | little core |
|---|---:|---:|
| keygen | 300 | 200 |
| sign | 2,000 | 1,000 |
| verify | 5,000 | 3,000 |

Reported: median, mean, p95, min, and the implied ops/s from the mean.

## Reading the numbers

- **Sign is a distribution.** Dilithium signing retries until the response vector is short enough
  (rejection sampling). On the same core the same call takes 246 µs or 1,363 µs depending on the
  draw. The median (466 µs) is the typical cost; the mean (592 µs) is what a server sees; p95
  (1,363 µs) is the tail that matters for latency SLOs.
- **Verify is nearly constant** (142.1 ± ~3 µs): no rejection sampling.
- **Little core is ~3.3× slower for verify, ~3.7× for sign** — frequency scaling explains ~25%
  (1.8 vs 2.3 GHz); the rest is microarchitecture (A76 vs A55).
- **Sustained load** (`bench_sustain.c`) runs back-to-back sign for 60 s and samples a CPU thermal
  zone (`thermal_zone18`, `cpu-0-0-usr`, values are milli-degrees C). No throttle appears in 60 s on
  this device; the SoC bottomed at 46.1 °C from a 35.7 °C idle start.

## What this does not measure

- **Not the Solana transaction path** — no TransactionV2 serialization, no account locking, no fee
  payment. It measures the cryptographic operation alone.
- **Not an optimized implementation.** AVX-512 code on a Xeon gets 16.65 µs/verify (nykdotdev's
  `fd_mldsa44`); this benchmark is portable reference C. A tuned ARMv8 build (SHA-3 instructions,
  NEON NTT) would do better. The number here is the *floor* of what the phone can do, not the ceiling.
- **Not a battery life test.** 60 s of load is not a day of wallet use.
- **Single device.** A Galaxy Z Flip3 (Snapdragon 888) was in the fleet but offline at measurement
  time; one device means one data point.

## Data files

- `results/results.json` — all numbers, machine-readable
- `results/sustain_big.txt` — raw per-second samples for the 60 s run
- `results/sustain_big.svg` — chart generated from the txt

## Reproducing

See the [README](../README.md#reproduce). The exact commands are the ones used for these numbers.
