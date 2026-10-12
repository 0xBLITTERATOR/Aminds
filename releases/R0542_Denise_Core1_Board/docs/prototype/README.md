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
