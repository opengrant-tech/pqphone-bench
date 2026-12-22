# Security

This repository is a benchmark harness — it contains no production cryptography and no secrets. It
links (by clone) to `pq-crystals/dilithium` and `orlp/ed25519` as unmodified upstream dependencies.

## Reporting

- Benchmark or documentation errors: open a normal issue.
- If you believe a finding in the results is wrong, include the device, compiler flags, and a raw
  output file.
- If you find a vulnerability in one of the upstream crypto implementations, report it to that
  project — not here.

## Scope note

The numbers are **not** a security proof and not a substitute for an audit. They measure one
implementation (portable reference C) on one device (Moto G40) under one load profile. Your results
may differ.
