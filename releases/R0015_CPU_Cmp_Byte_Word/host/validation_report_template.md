# R0015 — Host-Side Validation Report

Fill this in after running `cmake --build build --target verify`, per
Manifest Sec 34.9 (Validation Evidence Package).

**Date run:** 10/08/2026
**Operating system used:** Debian GNU/Linux 13 (trixie), Linux 6.12.100+deb13-arm64 aarch64
**Result of `test_cpu_cmp` (PASS/FAIL, paste last line — includes both R0012 and R0015 checks):** === RESULT: ALL CHECKS PASSED === (116 checks)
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
**`git diff --stat` on the eleven OTHER pre-R0015 test files shows zero changes (YES/NO):** YES
**R0012's own test_cpu_cmp.c checks remain textually present and passing, verified by inspection (YES/NO):** YES
**Both boundary matrices (byte and word) independently re-verified by hand/script (YES/NO):** YES (Python re-derivation matched all eight matrix rows exactly)
**The two updated tests assert real Z-set/never-modifies effect, not just "no longer NOT_IMPLEMENTED" (YES/NO):** YES (D0,D0 self-compare on both sizes, Z set, D0 verified byte-identical before/after)
**X confirmed genuinely unaffected at both widths, both starting states (YES/NO):** YES (dedicated set/clear tests at both byte and word width)
**R0001-R0014's own checks still pass unchanged (YES/NO):** YES (712 checks total across all twelve suites)

---
Once this report shows a clean PASS, R0015 has satisfied Gate 4
(Host-Side; Target N/A — see `../target/NOT_APPLICABLE.md`) and can
proceed to Gate 5.
