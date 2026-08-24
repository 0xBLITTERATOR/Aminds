# Specification — The MCL68 Integration Instrument

## S-1 — Standing, not experimental

MCL68 is part of `verify`. It runs on every build, from a clean
checkout, with no network. Removing it, or making `verify` stop
depending on it, is a decision requiring its own release and rationale.

## S-2 — The frontier is monotone (normative)

`MCL68_EXPECTED_MIN_STEPS` in `tests/mcl68/mcl68_run.c` records how far
the suite reaches.

- **It may only increase.** A release that lowers it has regressed
  something and must fix that instead.
- A release that pushes the suite further **must** raise it to the new
  value in the same release, so the progress is guarded from then on.
- Each change is recorded in the constant's own comment block with the
  release number and the finding that had been blocking.

Reaching `SIMHALT` ends the ratchet: the suite passes entire.

## S-3 — Diagnosis is generated, never authored

`tests/mcl68/assertion_sites.h` is produced by `tools/mcl68_sites.py`
from the suite's own assembler listing. It is not to be edited by hand.
If the vendored binary is ever updated, the header is regenerated in the
same release.

## S-4 — The harness stays outside the machine

The `--wrap` interposition is test-local. No file under `src/` or
`include/` may reference this harness, the flat memory, or the suite.
This harness and R0355's memfault harness never share a binary: both
wrap the same six symbols, and linking both would make which
interposition wins a link-order accident.

## S-5 — S-6 applies here too

R0367's S-6 governs MCL68 exactly as it governs the reference vectors.
MCL68's oracle is its author's reading of the Motorola manual,
cross-checked on Easy68K; it is not an Authorized Technical Ground Truth
source and does not outrank the MC68000 manual.

**No divergence MCL68 reports may be resolved by changing the CPU until
it has been investigated against the manual and the investigation
recorded.** Where the manual contradicts the suite, the suite is
quarantined with its reason — never matched silently to move the
frontier.
