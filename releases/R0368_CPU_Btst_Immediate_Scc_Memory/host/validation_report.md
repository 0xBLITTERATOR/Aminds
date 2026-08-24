# R0368 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro), GCC, CMake. **Date:** 2026-08-25.
**Build configuration:** `verify` runs Debug; the Release configuration
was built separately and independently (R0364's lesson — `verify` alone
would not have caught a Release-only failure).

## V-1 — Full suite

`cmake --build build --target verify` — **exit 0, 25,414 PASS, zero
FAIL.** No prior suite's result moved.

## V-2 — Release configuration

Builds clean, **zero warnings**.

## V-3 — Against the reference-vector track (R0367)

| | registers | sr | pc | memory | cycles |
|---|---|---|---|---|---|
| Scc (2500 cases) | 100% | 100% | 100% | 100% | **100%** |
| BTST (2500 cases) | 100% | 100% | 100% | 100% | 97.68% |

**Scc: 2500/2500 on all five dimensions simultaneously** — 16
conditions across every addressing mode, cycle counts included, against
an implementation this project did not write.

**BTST's 58 cycle misses are exactly the 58 `BTST Dn,#<data>` cases**
of H-1 — the deliberate, documented divergence in which the Authorized
manual was followed over the corpus. No other cell in the family moved.

Per R0367's S-5, that figure is stated with its cause attached rather
than rounded off.

## V-4 — The dispatch-index arithmetic, predicted then measured

`test_cpu_dispatch_index.c` asserts ADR-0018's counts exactly. They
were **derived before being observed**:

- BTST row: mask `0xF1FF` → 3 free bits → 8 opcodes.
- Scc: 16 conditions × (5 rows × 8 + 2 rows × 1) = 16 × 42 = 672.
- Total 680, so 44,944 → **45,624** covered and 20,592 → **19,912**
  uncovered; 1,394 → **1,507** rows.

The test's own independent enumeration reported `predicate covers 45624
opcodes; subset enumeration performs 45624 writes covering 45624`, and
`the table holds 1507 rows`. Prediction and measurement agree exactly,
which is what establishes that the 113 rows cover precisely the
intended set with no overlap and nothing wasted.

## V-5 — Boundary checks

- `git diff` on `am_memory.*`, `am_machine.*`, `am_status.h`: empty.
- The bus-path structural discipline check (ADR-0015 Decision 13)
  passes unchanged: `am_cpu.c` still contains zero calls to
  `am_memory_storage_*`.
- No dispatch row covers mode `001`, verified by construction and by
  `test_scc_memory_rows_do_not_swallow_dbcc` executing `0x54C8`.

## V-6 — Out-of-scope observation, recorded not acted on

With both forms closed, the MCL68 probe advances from 366 executed
instructions to **334,880** before stopping on the suite's exhaustive
ABCD test — a semantic divergence, not a decode gap. Independently
quantified against the reference vectors: **ABCD registers 88.84%,
sr 67.88%, memory 90.72%.**

Deliberately **not** addressed in this release. Registered as the next
release's subject.
