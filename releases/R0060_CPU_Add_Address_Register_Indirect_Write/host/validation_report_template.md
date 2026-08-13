# R0060 — Host-Side Validation Report

Filled in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:** 13/08/2026
**Operating system used:** Debian GNU/Linux 13 (trixie), Linux 6.12.100+deb13-arm64 aarch64
**Result of `test_cpu_add` (PASS/FAIL, paste last line — 233 checks):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_move` (PASS/FAIL, paste last line — regression check, unchanged file):** === RESULT: ALL CHECKS PASSED ===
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
**Result of `test_cpu_ext` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_swap` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_not` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_clr` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_moveq` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_instruction_cycle` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_reset` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_machine_skeleton` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `check_no_dynamic_allocation.sh` (PASS/FAIL):** [PASS] no malloc/calloc/realloc/free in src/machine/
**`git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`, `am_status.h`, `am_memory.*` is empty (YES/NO):** YES
**`git diff --stat` on all other pre-R0060 test files (including test_cpu_move.c) shows zero changes (YES/NO):** YES
**pc advances by exactly 2, confirmed (YES/NO):** YES
**Read-modify-write confirmed: Memory's own OLD value read and added, not overwritten (YES/NO):** YES
**Source register (Dn) confirmed unchanged (pure source, never the result) (YES/NO):** YES
**Full four-quadrant V/C boundary matrix confirmed with operand roles swapped (YES/NO):** YES
**A7-as-destination-address confirmed in both user and supervisor mode (YES/NO):** YES
**MOVE.L Dn,(An)'s own real opcode re-confirmed to still perform a plain overwrite, unaffected (YES/NO):** YES
**R0001-R0059's own checks still pass unchanged (YES/NO):** YES (4159 checks total across all twenty suites)

---
Once this report shows a clean PASS, R0060 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
