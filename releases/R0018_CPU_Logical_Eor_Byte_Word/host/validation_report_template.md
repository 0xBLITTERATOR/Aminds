# R0018 — Host-Side Validation Report

Fill this in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:** 10/08/2026
**Operating system used:** Debian GNU/Linux 13 (trixie), Linux 6.12.100+deb13-arm64 aarch64
**Result of `test_cpu_eor` (PASS/FAIL, paste last line — 118 checks):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_cmp` (PASS/FAIL, paste last line — corrected suite, 119 checks):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_or` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_and` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_sub` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_add` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
**Result of `test_cpu_move` (PASS/FAIL, paste last line — regression check):** === RESULT: ALL CHECKS PASSED ===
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
**`git diff --stat` on all thirteen other pre-R0018 test files shows zero changes (YES/NO):** YES (confirmed via `git diff --stat`: only `test_cpu_eor.c` and `test_cpu_cmp.c` show diffs, both expected and documented)
**Role-reversal tests at both new sizes manually traced by hand, confirmed as real discriminators (YES/NO):** YES (traced: swapping `reg_src`/`reg_dst` in `handle_eor_b_dn_dn`/`handle_eor_w_dn_dn` would make the corresponding role-reversal tests fail, not pass)
**`test_cpu_cmp.c`'s corrected test asserts EOR.B's real effect, not merely "no longer NOT_IMPLEMENTED" (YES/NO):** YES (asserts `AM_OK`, `D0 == 0x00000000`, `Z` set)
**R0001-R0017's own checks still pass unchanged (YES/NO):** YES (918 checks total across all fifteen suites)

---
Once this report shows a clean PASS, R0018 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
