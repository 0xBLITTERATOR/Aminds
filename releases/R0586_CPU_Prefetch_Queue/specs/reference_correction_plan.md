# R0586 - Gate 1 specification, section E: the Reference correction plan (ONE base-plus-patch, the twelfth, after R0585's eleventh)

2026-12-12. Sonnet 5.5. Status: PROPOSED for ratification with the amendment text. Gate 1 writes NOTHING under `reference/`; this is the plan Gate 3 executes (ADR-0023 Amendment A1; `reference/README.md` "The procedure", steps 1-6).

**Why a patch at all, and under which reading of Manifest 2.3.1.** 2.3.1 allows the Reference to be corrected "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (4.3.1) - never to follow the new machine". The primary ground truth is SILENT on the order of the fetch-ahead against a write (`specs/order_table.md` preamble); the Reference is NOT shown wrong against a primary source. The machine's CPU IS the Reference's `am_cpu.c` (ADR-0065 D1; `diff src/machine/am_cpu.c reference/src/machine/am_cpu.c` is empty at `9ebca7a5`), so a change in one tree only would make the Oracle fail on every title where the rule fires. The reading offered to him (ratification question Q6): the Reference makes King's Quest I and RoboCop 3 execute words a real 68000 does not execute, two originals that run on a real A500, the admitted class of R0458's CC-18', R0584's and R0585's corrections; it is a reading of 2.3.1, not a finding, at the grade of the declared convention CC-51. Same shape as R0585's A2.6. **If he refuses (Q6 b):** no Reference patch; the machine's change cannot land either (the two trees would differ and the Oracle's epsilon = 0 would fail on any firing title), so the release does not proceed to Gate 3 and the two titles stay open in the register. This is stated, not hidden.

## 0. The dependency: R0585 is the base and is frozen
`main` at `9ebca7a5` carries eleven corrections (the eleventh `frozen-reference-r0585`). This patch is cut against the named commit `8aa205e5` plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565, R0580, R0584 and R0585 applied strictly in order; its file name sorts after them (`R0586_cpu_prefetch_queue.patch` > `R0585_copper_skip_halt.patch`). No release is open beside this one (R0585 is merged). If a release freezes first, the patch is re-cut mechanically (only context lines change) and the count words are re-read; recorded at Gate 5.

## 1. The patch
- **Name:** `reference/corrections/R0586_cpu_prefetch_queue.patch`.
- Paths `a/src/machine/am_cpu.c` and `a/include/aminds/am_cpu.h` only (step 1: never a path outside `a/src/machine` and `a/include/aminds`). If the memory accessor needs a change, `a/src/machine/am_memory.c` too (Gate 3 states which in its record; the spec's F1 shape needs none).
- Hunks: the three new members (header, one hunk); `am_cpu_init`/`am_cpu_reset` (two); the dispatch entry data and the dispatch snapshot (a few); the extension-word-1 helper and its call sites (the many-site part: the number of hunks is recorded at Gate 3); the tail update; the invalidating events (flow, exception, SR change). The count is not known at Gate 1 and is not estimated here.
- **The text is the machine's, statement for statement, with NO declared form difference** (a `check_r0586_twins.sh` in this release's `tests/host/`, R0585's form).
- **Not in the patch:** every other file; the tail bus read; every `(n, r, w)` row; the HAL; the new machine's own instruments.

## 2. How it is made (Gate 3, step 3 of spec section 12)
1. Write the change in the Reference tree's working copy, exactly the spec's text.
2. Produce the patch: extract the named commit with every earlier patch applied into a clean directory under `/home/francesco/aminds-build/`, `diff -u` against (1), with `a/` and `b/` prefixes.
3. Strict application on a second clean extract: the eleven earlier patches, then this one, `git apply --check` then `git apply` (no fuzz). Result equal to (1) byte for byte.
4. `reference/src` made equal to the result; `MANIFEST.sha256` regenerated.
5. The README correction table gains one row in the form of R0585's: `corrections/R0586_cpu_prefetch_queue.patch` | `<sha256>` | R0586 (ADR-0035 Amendment A1, CC-51, RATIFIED by Francesco `<date>`, `<his words>`; the files above): the 68000 holds two words ahead (IRD, IRC); consumed values come from them; per-form order of refill and write per the order table; no bus cycle added or moved | `frozen-reference-r0586`.
6. `tests/check_reference_frozen.sh` passes with `verify` (it counts patches generically).
7. A release check `tests/host/check_reference_correction_r0586.sh` (R0585's harness extended to the twelfth patch, in this release's own file): the guard passes on the tree as it is ("plus 12 correction(s)") and FAILS on each tampered copy (a byte in `reference/src`, the patch deleted, edited, an extra file, the README hash changed, the row removed, a stale row, a thirteenth patch without a row, patch+manifest+tree consistently changed with the README untouched); strict application (REFUSED against a base with one context line altered, ACCEPTED against the unaltered base, `patch --fuzz=0 -p1` likewise, no `.orig`/`.rej`); it touches exactly the files named above; the new members' names occur in `reference/` exactly as in `src/`.
8. Goldens: `specs/goldens_plan.md`, expected UNCHANGED.
9. **The older guards' counts (eleven -> twelve)** are amended where they live, each annotated "(R0586: was eleven)": the `check_reference_correction_r0531.sh` ... `r0585.sh` family and the T-REFGUARD echo lines in `CMakeLists.txt`. Frozen records (`reference_identity.out`) are not amended.

## 3. The tag and the freeze (Gate 5)
The tag `frozen-reference-r0586` on the commit that lands on `main`; `frozen-reference` stays at `8aa205e5`. The twelfth correction is recorded in `CLAUDE.md` item 1 ("corrected N times"), the milestone state file and the residual register. Rollback: delete the patch file and its README and manifest lines (the guard asserts the three together).

## 4. What the Reference is NOT given
**The barrier hash: the three new members are hashed in `line_barrier` (machine side, group 2, spec section 3) and the Reference is given the members and the CPU text, NOT `line_barrier`** (stated explicitly, Gate 2 change 3). Nothing of the HAL; the barrier/hash/size-pin instruments; the scratch probe (`AM_PFPROBE`, the op/w1/w2 log) and every `getenv`/`fprintf`.
