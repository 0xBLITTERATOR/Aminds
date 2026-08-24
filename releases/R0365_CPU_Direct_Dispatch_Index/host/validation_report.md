# R0365 — Host-Side Validation Report

Date: 2026-08-24 · Host: aarch64 Linux VM on Apple silicon, GCC 14.2

Gate 4 was run independently in the orchestrating session, from clean
build directories, rather than accepted from Gate 3's report.

| | Debug | Release |
|---|---|---|
| build | 0 warnings | 0 warnings |
| `verify` | **25,356 [PASS] / 0 [FAIL]** | — |
| `ctest` | — | **120/120** |

- **`k_opcode_table` byte-identical to `HEAD`**: 137,308 bytes on both
  sides, compared programmatically.
- `g_dispatch_index` confirmed a local `.bss` symbol (`nm`: type `b`),
  131,072 bytes.
- Zero-diff on every protected file; the changed set is exactly the
  specification's expected list plus the two disclosed CMake additions.
- **Timed guest, Release, measured here: 15.339 s → 0.773 s**, i.e.
  **2.477x → 49.139x real Amiga speed**, with 26,916,013 steps and
  134,782,605 colour clocks **bit-identical** to the pre-change run.
- Workload disclosure (R0363's rule): that guest is `SUBQ` (row 767)
  and `BNE.S` (row 1,341), the most scan-unfavourable workload in the
  repository. A MOVE-heavy mix gains less.
