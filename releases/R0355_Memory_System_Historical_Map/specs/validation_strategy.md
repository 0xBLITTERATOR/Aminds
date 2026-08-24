# R0355 — Validation Strategy

- New suite `test_memory_map.c` per the spec's §7 (8 groups).
- The migration executes under D8/C2's rule: enumeration first
  (documented in docs/), then per-class edits, then the FULL verify
  green — 0 failures, 0 warnings. The migrated failure-atomicity tests
  must still prove atomicity: spot-verify by temporarily breaking one
  wrapper path locally during development if needed (never committed).
- Gate 4 scans: no `AM_MEMORY_INTERIM_SIZE` reference anywhere;
  `check_bus_discipline.sh` still green (no storage-sextet calls from
  am_cpu.c; the harness lives in tests/ and is exempt by path);
  zero-diff list per spec §8.
- Expected count movement: large (41 suites touched); the release's
  host report reconciles the final total explicitly against the 23,797
  baseline, listing per-suite deltas for the migrated files.
- Bare-Metal Target Validation: N/A (no target code; the 16 KiB stack
  constraint is documentation).
