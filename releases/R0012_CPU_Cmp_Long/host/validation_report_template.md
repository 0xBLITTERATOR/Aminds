# R0012 — Host-Side Validation Report

Fill this in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:** 10/08/2026
**Operating system used:** Debian GNU/Linux 13 (trixie), Linux 6.12.100+deb13-arm64 aarch64
**Result of `test_cpu_cmp` (PASS/FAIL, paste last line):** === RESULT: ALL CHECKS PASSED === (41 checks)
**Result of `test_cpu_sub` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_add` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_move` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_ext` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_swap` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_clr` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_not` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_moveq` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_instruction_cycle` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_reset` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_machine_skeleton` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `check_no_dynamic_allocation.sh` (PASS/FAIL):** [PASS] no malloc/calloc/realloc/free in src/machine/
**`git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`, `am_status.h`, `am_memory.*` is empty (YES/NO):** YES
**`git diff --stat` on all eleven pre-R0012 test files shows zero changes (YES/NO):** YES
**V/C boundary matrix independently re-verified by hand/script (YES/NO):** YES (Python re-derivation matched all four matrix rows exactly)
**No register (including destination) is ever written by handle_cmp_l_dn_dn (YES/NO):** YES (dedicated tests + code inspection: only reads of cpu->d[], no writes)
**R0001-R0011's own checks still pass unchanged (YES/NO):** YES (463 checks total across all twelve suites)

---
Once this report shows a clean PASS, R0012 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
