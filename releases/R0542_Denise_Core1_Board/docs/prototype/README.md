# R0542 Gate 1 - the prototype (non-normative; the scratch tree, outside the repository, was deleted)

Three claims of ADR-0081 / `specs/denise_core1_board.md` were tested before they were written down. Nothing here is the Gate 3 code; nothing was booted; no ROM, ADF or firmware byte is in the tree. Base: `main` at `9e91961e`.

| claim | result | file |
|---|---|---|
| **P1** `am_cores_worker_step` with `am_cores_worker_run` as its loop passes R0541's host tests | the whole `cores_*` suite passes except two frozen texts that pin the old shape (CS3 of `check_cores_structure.sh`; mutant 12's anchors in `mutate_cores.sh`), which are amended where they live (A81 D16); with those two amended in a scratch `git clone`, the structure check, its self-test and the OFF-identity pass and mutant 12 is KILLED | `p_g1_host_ctest.out`, `am_cores_step.patch` |
| **P2** `am_cores.c` without LTO links in a cores board image with `-mno-outline-atomics` (descriptor-addressed assembly worker, `b.hi`) | links with the neutral wrapper and with the step-loop wrapper; 0 `__aarch64_*` symbols; `.bss` 6,257,344 | `p_g1_link.out` |
| **P3** the W9 scan on that image | rules 1-4, 6, 7: `violations: none` on both wrappers (10 functions reachable, all in the allow-list; the exclusive pair only in `am_lock_take` in the range, and in the whole image only in `am_lock_take`, `am_lock_try` and `dw_loop`'s one `ldaxr`); five listing mutants each killed by their rule | `p_g1_w9.out` |
| (also) the forced-wait LFSR | 32-bit Galois, mask `0x80200003`, seed `0x0000ACE1`: period 4,294,967,295 | `lfsr.c`, `lfsr.out` |

**What it did not do (and ADR-0081 says so):** build the PMU pair or run anything on core 1's PMU (F-K); run the worker on any core; check the scanner's rule 5 (literals) or rules 8-9 (those are Gate 3's `check_den_worker.sh`); run `cores_mutants` in full (28 mutants; only mutant 12 was rerun, the one the change touches).

Reproduce: `bash p_g1_proto.sh host <scratch> [out]` (P1, about 15 minutes) and `bash p_g1_proto.sh board <scratch> [out]` (P2, P3, about 15 seconds; needs `aarch64-none-elf-gcc` 15.2). Both build from `git archive HEAD` in a directory outside the repository.

## Revision 2 and 2.1 (Gate 2 attempts 1 and 2)

| claim | file |
|---|---|
| **P4** (rev 2) the committed pins against the observation wiring; R16 and R18 in the ON view; the control (rev 1's wiring passes the committed script) | `p_g2_pins.out`, `p_g2_wiring.patch` (a static check only; superseded by the next row) |
| **P5** (rev 2) the K cell's seqlock codegen | `p_g2_kcell.c`, `p_g2_kcell.out` |
| (rev 2) the forced-wait LFSR's correlation | `p_g2_lfsr_corr.c`, `p_g2_lfsr_corr.out` |
| **P6** (rev 2.1, CA) **all five rules of row (17)** in the ON view against the revision 2.1 wiring: the exact declared list (R18 (a) x1 with 11 paths at 22 sites, R18 (b) x2, R17 (e) (2) x2, plus R0541's R17 finding); the `_Atomic` copies' form; **the wiring compiled** for C, H, W, K and the default configurations preprocessed against the base | `p_g2r21_onview.out`, `p_g2r21_wiring.patch` |

The rev 2.1 scratch tree was `/home/francesco/projects/r0542-rev21-scratch/` (outside the repository, deleted afterwards). No ROM, ADF or firmware byte is in this directory; the Kickstart ROM was read in place by the scratch configure step only.

## Amendment A1 (2026-10-12; `docs/adr_0081_A1.md`) - none of it is Gate 3 code

Scratch tree outside the repository (a `git archive` of `b8b02b17`), deleted after; only text is kept here. `a1_steplen.c`/`.out`: the lines closed by every step of *State of the Art* (serial, host), 3,100 fields. `a1_hold_depth.patch`: the prototype's changes to `am_cores.h`, `am_machine.c`, `am_bus.c` and the forced-wait wrapper (with measure-only `FW_STATS` counters that the image would not have). `a1_proof_harness.c`: `test_den_worker_asm`'s harness cut to one scenario, with the F-line digest, the wait counts and the hold statistics printed. `a1_proof.out`: the runs R1-R7 (3,100 fields; serial 256; ratified wrapper 256; hold 256; hold 32 at the board's constants; hold 32 at a host-calibrated ratio; hold 256 calibrated; hold 32 stress). `a1_explore.out`: hold against no hold at four delay moduli, 300 fields. `a1_bf_e2e_depth32.out`: `test_cores_bf_e2e` (the H stage's loop through `board_compare.sh`) at depth 32. `a1_checks.out`: the committed observation and structure checks on the prototype. `a1_den_worker_asm_base.out`: the existing test at the base. The host's wall times are not comparable with the board's (24 MHz counter, a faster core 0, load average about 6 on 4 CPUs).

## Amendment A1 revision 2 (2026-10-12; Gate 2 attempt 1's conditions applied) - none of it is Gate 3 code

`a1r2_hold_depth.patch`: the clean change set (the hold at **trigger 4**, `AM_DEN_DEPTH` with its range `_Static_assert`, one 64-byte-aligned state struct, no override knob, no `FW_STATS`) against the tree at `a080e31c`. `a1r2_fwstats.patch`: the measure-only counters laid over it, used for the host run only. `a1r2_proof.out`: R1 (serial) and R4 (hold, depth 32, board constants, trigger 4, 3,100 fields) with the real assembly worker: digest and row chain equal to the serial run's, `fqw` 76,424, `wws` 3,054. `a1r2_checks.out`: `check_cores_structure.sh` CS1-CS10 (with git history, so CS7 is meaningful) and `check_component_observation.sh` (19 PASS) on a clone with the patch applied, and the range assert's behaviour. Scratch tree `/home/francesco/projects/r0542-a1r2-scratch/` (outside the repository), deleted after; only text is kept here. R3 and the stress run were not re-run at trigger 4 (stated in `a1r2_proof.out`). No ROM, ADF or firmware byte is in this directory.
