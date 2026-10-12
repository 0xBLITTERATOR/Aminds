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
