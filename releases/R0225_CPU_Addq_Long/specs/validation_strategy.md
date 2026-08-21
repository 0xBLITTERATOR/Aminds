# Technical Specification — Validation Strategy
Release: R0225_CPU_Addq_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_addq.c` (new file, new mnemonic, 44 checks) —
same dependency-free `[PASS]`/`[FAIL]` style as every prior suite:

- returns OK, advances PC by 2, no extension words;
- basic sum correctness;
- the quick-data field's "0 means 8" encoding rule, verified against
  the RAW opcode bit pattern, not just the test helper's own
  convenience wrapper;
- a nonzero data field's own literal value (7);
- register-field extraction/isolation (`poison_registers`);
- N/Z at result-sign/zero boundaries;
- **V boundary facts**: positive-quick-data overflow (V=1,C=0),
  unsigned wrap with no signed overflow (V=0,C=1), ordinary case
  (V=0,C=0) — THREE reachable rows, not ADD's own four, since the
  fourth (negative+negative overflow, V=1 AND C=1) is structurally
  UNREACHABLE for ADDQ (quick data is always positive) — proven by a
  dedicated sweep-based regression across every quick-data value at
  the tightest boundary, not just argued;
- **X mirrors C** exactly, both when set and when cleared;
- system byte unaffected;
- misdecode regressions: an ADDQ-to-An-shaped opcode (mode 001) does
  NOT match (with a full-state `memcmp` proving zero side effects on
  rejection); ADDQ.B/ADDQ.W-shaped opcodes (size 00/01) do NOT match;
  a SUBQ.L-shaped opcode (bit 8 set) does NOT match; an ADDQ.L
  `<ea>`-shaped opcode (mode 010, memory-addressing) does NOT match;
- determinism / repeated-execution reproducibility.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

Every pre-R0225 test file requires **zero source edits** - verified
via `git diff --stat` showing no changes. `test_cpu_addq.c` is a new
file for a new mnemonic, matching R0010's own precedent for
`test_cpu_add.c`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0225 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h` and
`am_memory.h`/`am_memory.c`.

## Boundary-value hand verification

The V/C reachability argument in `addq_semantics.md` (that V and C can
never both be set) was independently re-derived by hand during Gate 4,
then proven programmatically by `test_addq_l_v_and_c_are_never_both_set`,
which sweeps the full boundary rather than relying on a single example.
