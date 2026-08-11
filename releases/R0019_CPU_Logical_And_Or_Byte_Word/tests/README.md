# R0019 — Test Assets

- `tests/machine/test_cpu_and.c` (repository root) — **extended in
  place** (same file R0016 created, joint ownership). 77 new checks
  (113 total). The `and_opcode(dst, src)` helper is generalized to
  `and_opcode(match, dst, src)` plus `and_l_opcode`/`and_b_opcode`/
  `and_w_opcode` wrappers, mirroring `test_cpu_add.c`'s and
  `test_cpu_eor.c`'s own generalization pattern exactly. New `.B`/`.W`
  sections mirror the file's own 16-test `.L` structure, adding two
  partial-width-specific tests per size (source's stale bits don't
  leak, destination's stale bits preserved) plus one cross-size test.
  See the parent Release Document, Section 2, and
  `../specs/logical_and_or_semantics_bw.md`.
- `tests/machine/test_cpu_or.c` (repository root) — same treatment as
  `test_cpu_and.c`, OR instead of AND (bitwise `|`, `0x80C0`-shaped
  DIVU.W regression instead of `0xC0C0`-shaped MULU.W). 77 new checks
  (113 total).
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c`, `test_cpu_eor.c` (repository root, R0002-R0018) —
  deliberately **not** modified, including `test_cpu_cmp.c`: unlike
  R0018's EOR.B correction, this Release's own real opcodes
  (`0xC000`/`0xC040`/`0x8000`/`0x8040`) were checked directly and
  found to collide with no existing regression-opcode constant in any
  other file. All thirteen continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that the four new
  AND.B/W/OR.B/W table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
