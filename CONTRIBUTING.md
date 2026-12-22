# Contributing

This is a measurement repo: the most valuable contribution is **another device** measured with the
same method.

## Adding a device

1. Run the three benchmarks on the device (see the README `Reproduce` section) with the governor fixed
   and a core pinned.
2. Add a `results/<device>-<soc>.json` with the same shape as `results/results.json`.
3. Add the device row to the README table and to `docs/METHODOLOGY.md`.
4. Include the raw per-second file if you ran `bench_sustain`.

## Rules that keep numbers comparable

- single-threaded, pinned core (`sched_setaffinity`), governor `performance`
- reference C implementations unless clearly labeled (then name the implementation and flags)
- report median **and** p95 (sign is a distribution — rejection sampling)
- say which core (big/little), clock, and compiler
- note whether the device was charging, and whether the screen was on

## Code changes

One logical change per PR. Keep the C harness dependency-light (libc + `clock_gettime`).
By contributing you agree that your contributions are licensed under the MIT license.
