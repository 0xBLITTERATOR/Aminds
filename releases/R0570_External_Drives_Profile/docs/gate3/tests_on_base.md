R0570 GATE 3 - TESTS FIRST: THE NEW TESTS ON THE BASE (spec 12; Manifest §5.1, §5.5)
==================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent (frontmatter model: opus); effort as configured
in ~/.claude/settings.json (modelSettings claude-opus-5-5 effortLevel "high"); the repository's .claude/settings.json carries no model pin.

THE ORDER, AS IT HAPPENED (a recorded deviation from spec 12's "tests first"): the XD code of src/machine, include/aminds and
tools/refexport was DRAFTED before the test files were written. Mitigation, in this order: every test source was written before any of the
new code was compiled or run (so no expectation was tuned to an observed value: the expectations are transcribed from the AHRM nodes, the
ratified text and arithmetic, R0467's oracle rule); each new test source was compiled against the BASE and fails there (below); the 21
mutants of mutants_record.md show the tests discriminate.

The base: d305de85 (R0570's Gate 1 placement commit, main 74e5a65c plus documents; no src/, include/, tools/ change). Each source was
compiled with the XD definition against the base's headers, from a git archive outside the work tree:
  cc -std=c17 -Wall -Wextra -DAM_EXT_DRIVES -I<base>/include -I<base>/releases/R0462_Drive_And_Medium/docs/analysis -fsyntax-only <test>.c
under flock -x /home/francesco/aminds-build/.timing.lock, nice -n 19.

  == test_xd_units (base d305de85, -DAM_EXT_DRIVES)
  errors: 149
  base-src/releases/R0570_External_Drives_Profile/tests/host/test_xd_units.c:37:92: error: ‘am_machine_t’ {aka ‘struct am_machine’} has no member named ‘ext’
  base-src/releases/R0570_External_Drives_Profile/tests/host/test_xd_units.c:64:11: error: implicit declaration of function ‘am_bus_drive_recompute’; did you mean ‘am_bus_trace_compare’? [-Wimplicit-function-declaration]
  base-src/releases/R0570_External_Drives_Profile/tests/host/test_xd_units.c:72:19: error: ‘am_bus_t’ {aka ‘const struct am_bus’} has no member named ‘ext’
  exit=1
  == test_xd_layout (base d305de85, -DAM_EXT_DRIVES)
  errors: 1
  base-src/releases/R0570_External_Drives_Profile/tests/host/test_xd_layout.c:18:57: error: ‘am_machine_t’ {aka ‘struct am_machine’} has no member named ‘ext’
  exit=1
  == kickstart_r0570 (base d305de85, -DAM_EXT_DRIVES)
  errors: 15
  base-src/releases/R0570_External_Drives_Profile/tests/host/kickstart_r0570.c:84:54: error: ‘am_machine_profile_a500_pal_df1’ undeclared (first use in this function); did you mean ‘am_machine_profile_a500_pal’?
  base-src/releases/R0570_External_Drives_Profile/tests/host/kickstart_r0570.c:85:58: error: ‘am_machine_profile_a500_pal_df1_df2’ undeclared (first use in this function); did you mean ‘am_machine_profile_a500_pal’?
  base-src/releases/R0570_External_Drives_Profile/tests/host/kickstart_r0570.c:86:58: error: ‘am_machine_profile_a500_pal_df1_df3’ undeclared (first use in this function); did you mean ‘am_machine_profile_a500_pal’?
  exit=1
  == bus_trace_r0570 (base d305de85, -DAM_EXT_DRIVES)
  errors: 1
  base-src/releases/R0570_External_Drives_Profile/tests/host/bus_trace_r0570.c:95:20: error: ‘am_bus_t’ {aka ‘struct am_bus’} has no member named ‘drv_next’
  exit=1

READING: all four FAIL on the base - the profiles, ext[], drv_next and the bus's recompute do not exist there; the facts they test (the
units' selects, the identification, the merged word, D-PBON (b)'s convention, the hash of attached units) have no implementation to pass.
The shell runners (oracle_r0570.sh, kickstart_r0570.sh, mutate_r0570.sh, build_identity_r0570.sh, hotloop_r0570.sh) need refexport_xd,
r0570_kickstart_probe and the XD libraries, which the base does not build; check_xd_hunks.sh on the base reports "no file under
src/machine, include/aminds or tools/refexport differs" (H1 FAIL) by construction.
The amended structure checks were each shown to FAIL on a planted defect (mutants_record.md, S1-S6) and to PASS on the base's own text
where their old clauses apply (structure_checks.md).
