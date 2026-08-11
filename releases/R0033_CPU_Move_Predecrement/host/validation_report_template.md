# R0033 — Host-Side Validation Report

Fill this in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:**
**Operating system used:**
**Result of `test_cpu_move` (PASS/FAIL, paste last line — 544 checks):**
**Result of `test_cpu_dbcc` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_scc` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_bsr_rts` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_bcc` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_bra` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_eor` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_or` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_and` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_cmp` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_sub` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_add` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_ext` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_swap` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_not` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_clr` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_moveq` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_instruction_cycle` (PASS/FAIL, paste last line — regression check):**
**Result of `test_cpu_reset` (PASS/FAIL, paste last line — regression check):**
**Result of `test_machine_skeleton` (PASS/FAIL, paste last line — regression check):**
**Result of `check_no_dynamic_allocation.sh` (PASS/FAIL):**
**`git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`, `am_status.h`, `am_memory.*` is empty (YES/NO):**
**`git diff --stat` on all eighteen other pre-R0033 test files shows zero changes (YES/NO):**
**Decrement-before-access ordering hand-traced against `handle_move_l_pd_dn`'s own source (YES/NO):**
**A7 aliasing verified on BOTH read and write-back side, in BOTH user mode and supervisor mode (YES/NO):**
**Overflow-wraparound failure path confirmed to exercise the correct bounds-check branch (YES/NO):**
**BOTH R0025's own MOVE.L (An),Dn AND R0029's own MOVE.L (An)+,Dn confirmed unaffected by this Release's own new row (YES/NO):**
**R0001-R0032's own checks still pass unchanged (YES/NO):**

---
Once this report shows a clean PASS, R0033 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
