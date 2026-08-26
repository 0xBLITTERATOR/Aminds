# R0403 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

The review's own D4 dimension IS the host validation:

- `verify` built and run from a fresh tree by the reviewer:
  **25,522 PASS, 0 FAIL, 124 suites, exit 0**.
- All **18 distinct `RXXXX` citations** in the artifact resolve to real
  releases; both ends of every milestone range check out.
- All **six load-bearing figures** traced to frozen artifacts with
  dates (547 bytes, `b9137c74…`, 26,916,013 instructions, 134,782,605
  CCK, 5.095 s, 7.45×).
- One measurement performed rather than argued: a full-run bus trace of
  the reference workload needs **1,540.20 MiB** (extrapolated from
  8,000,000 records captured at 2.5 records/boundary), which grounds
  finding F27 against a 1 GB board that forbids dynamic allocation.

`git diff` outside the release directory and the campaign ledger:
**empty.**
