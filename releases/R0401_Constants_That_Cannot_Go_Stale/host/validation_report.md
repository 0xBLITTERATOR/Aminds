# R0401 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Suite

`verify`: **25,524 PASS across 124 suites, zero FAIL** — identical to
before this release. The one assertion added is compile-time and
changes no count.

MCL68: **`ALL_DONE`**, 16 quarantined assertions.

## V-2 — The benchmark, computed

```
   1514 rows, 54024 covered opcodes, one write each; 11512 uncovered.
   the naive double loop would cost 99221504 tests for the same result.
```

Every figure derived from the index that was just built.

## V-3 — `amcheck`, and the verbatim check

```
Aminds - Virtual Amiga Platform
Build check OK
  a machine composes            : yes
  opcodes the CPU decodes       : 54024 of 65536
  opcodes not decoded           : 11512
```

`diff` against `docs/guides/build-and-verify.md`'s transcription:
**clean**.

`amcheck` derives 54,024 / 11,512 by executing every opcode, and the
dispatch-index test asserts the same figures from the table's masks.
**Two independent methods, same answer.**

## V-4 — The oracle disclosure

Printed unconditionally at the end of every `verify` run:

```
=== Oracles exercised by this run ===
  [x] the in-house acceptance suites
  [x] MCL68 - the MicroCoreLabs opcode suite, run as a real 68000 program
  [ ] SingleStepTests/m68000 - NOT RUN BY THIS TARGET
      ~138 MB of third-party data, deliberately not committed.
      It is the oracle that found most of the real defects in
      R0367-R0393, so a green run here is NOT the whole story.
      Fetch it with tools/fetch_vectors.sh, then sweep it with
      tools/vecflat.py piped into build/am68k_vectors.
```

## V-5 — Surviving occurrences of the stale figures

**6**, each accounted for: 2 explicit historical citations preserved on
purpose, 4 this release's own explanations of the figures it removed.
Zero remain as live claims about the system.
