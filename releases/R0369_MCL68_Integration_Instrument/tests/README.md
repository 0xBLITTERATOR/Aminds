# R0369 — Tests

New:
- `tests/mcl68/Test_Suite.bin` — the vendored suite (MIT, 61,480 bytes).
- `tests/mcl68/PROVENANCE.md` — licence, origin, and an honest account
  of what the instrument is and is not.
- `tests/mcl68/assertion_sites.h` — generated, 1,106 assertion sites.
- `tests/mcl68/mcl68_run.c` — the runner and the frontier ratchet.
- `tools/mcl68_sites.py` — the generator.

Reading the output: the runner prints its finding **every run**, by
name, even when it passes. A green result here means "no regression
against the recorded frontier", not "the CPU is correct" — and the
runner says so in as many words rather than leaving the reader to infer
it.
