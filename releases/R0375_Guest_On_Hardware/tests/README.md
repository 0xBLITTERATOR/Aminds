# R0375 — Tests

`tests/execution/frozen/` now holds what R0362 did not commit:

- `rulez68k.bin` — 547 bytes, the guest R0362 measured.
- `rulez68k.bin.sha256` — `b9137c74…`.
- `rulez68k.golden` — the deterministic block of a host Release run,
  which reproduced R0362's recorded figures exactly.

The golden deliberately excludes the wall-clock line, which is a
property of whatever machine is running and is the one thing that
legitimately differs between host and target.
