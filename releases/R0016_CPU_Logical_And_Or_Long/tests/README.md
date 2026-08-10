# R0016 — Test Assets

- `tests/machine/test_cpu_and.c` (repository root) — **new file**, new
  mnemonic. 34 checks.
- `tests/machine/test_cpu_or.c` (repository root) — **new file**, new
  mnemonic. 34 checks. Both mirror `test_cpu_clr.c`/`test_cpu_not.c`/
  `test_cpu_swap.c`'s R0006 precedent: one file per mnemonic even
  though bundled in a single Release, since AND and OR are genuinely
  different mnemonics sharing zero new mechanism.
- Neither test file needs a V/C boundary matrix (unlike
  `test_cpu_add.c`/`test_cpu_sub.c`/`test_cpu_cmp.c`) - V and C are
  unconditionally cleared for AND/OR, confirmed with a single
  assertion each.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c` (repository root, R0002-R0015) — deliberately
  **not** modified, including `test_cpu_cmp.c`: the EOR/CMPM
  documentation finding recorded in `../specs/logical_semantics.md` is
  for a future EOR Release's own Gate 0, not this Release's concern.
  All twelve continuing to pass unmodified, with zero-line `git
  diff`s, is the regression proof that AND.L/OR.L's new dispatch table
  rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
