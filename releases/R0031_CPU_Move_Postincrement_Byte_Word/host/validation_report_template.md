# R0031 — Host-Side Validation Report

Fill this in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:**
**Operating system used:**
**Result of `test_cpu_move` (PASS/FAIL, paste last line — 433 checks):**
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
**`git diff --stat` on all eighteen other pre-R0031 test files shows zero changes (YES/NO):**
**A7 byte-size exception (+2, not +1) confirmed in BOTH user mode and supervisor mode, contrasted against a non-A7 register's own +1 (YES/NO):**
**Word-size A7 postincrement confirmed to be the SAME +2 any other register gets (no exception at word width) (YES/NO):**
**`postincrement_byte_amount` hand-traced across all eight register values 0-7 (YES/NO):**
**Destination's stale upper bits confirmed preserved at both sizes (YES/NO):**
**R0001-R0030's own checks still pass unchanged (YES/NO):**

---
Once this report shows a clean PASS, R0031 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
