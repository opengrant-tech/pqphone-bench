# Changelog

## [0.1.0] — 2026-12-22

### Added

- `bench_dilithium.c` — ML-DSA-44 (Dilithium2 ref, FIPS 204) keygen / sign / verify timing, JSON-free
  line output, core pinning via `sched_setaffinity`
- `bench_ed25519.c` — ed25519 baseline (orlp/ed25519 ref)
- `bench_sustain.c` — 60 s continuous sign load + per-second CPU thermal zone sampling
- `results/results.json` — all measured numbers, machine-readable
- `results/sustain_big.txt` — raw per-second data (60 lines)
- `results/sustain_big.svg` — chart generated from the raw data
- `docs/METHODOLOGY.md` — setup, sample sizes, caveats
- `Makefile` — fetch reference deps, build, run
