# R0027 — Host-Side Validation Report

Fill this in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:** 11/08/2026
**Operating system used:** Debian GNU/Linux 13 (trixie), Linux 6.12.100+deb13-arm64 aarch64
**Result of `test_cpu_move` (PASS/FAIL, paste last line — 220 checks):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_dbcc` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_scc` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_bsr_rts` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_bcc` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_bra` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_eor` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_or` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_and` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_cmp` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_sub` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_add` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_ext` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_swap` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_not` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_clr` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_moveq` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_instruction_cycle` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_reset` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_machine_skeleton` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `check_no_dynamic_allocation.sh` (PASS/FAIL):** [PASS] no malloc/calloc/realloc/free in src/machine/
**`git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`, `am_status.h` is empty (YES/NO):** YES
**`git diff --stat` on all eighteen other pre-R0027 test files shows zero changes (YES/NO):** YES
**`read_address_register`'s own reuse at both sizes hand-traced to confirm no out-of-bounds `cpu->a[7]` access under any input (YES/NO):** YES
**A7 aliasing verified in BOTH user mode and supervisor mode, at both sizes (YES/NO):** YES
**`am_memory_read8`/`write8`'s own bounds-check boundary (`AM_MEMORY_INTERIM_SIZE - 1` succeeds, `AM_MEMORY_INTERIM_SIZE` fails) hand-traced (YES/NO):** YES
**Destination's stale upper bits confirmed preserved at both sizes (two-sided partial-width write) (YES/NO):** YES
**R0001-R0026's own checks still pass unchanged (YES/NO):** YES (2066 checks total across all twenty suites)

---
Once this report shows a clean PASS, R0027 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
