# Technical Specification — Validation Strategy
Release: R0037_CPU_Move_Displacement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 40 new checks, 770
total in this suite), 23 tests covering:

- basic effective-address fetch (`fetches_value_from_effective_
  address`), distinct positive- and negative-displacement tests (the
  negative one proving sign-extension explicitly, contrasted against
  the positive one), and a zero-displacement test confirming it
  collapses to the same address plain indirect (R0025) would use
- `pc` advancing by exactly 4 (not 2) - the first two-word MOVE
  addressing-mode instruction
- address register left completely unchanged (no auto-modifying side
  effect, contrasted explicitly against postincrement/predecrement)
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`)
- A7 aliasing in both user mode (`usp`) and supervisor mode (`ssp`) -
  confirming `read_address_register`'s own existing behavior applies
  unchanged, with no new exception
- TWO distinct failure-point tests: the extension-word read itself
  failing, and the extension word succeeding but the effective-address
  read failing - each confirmed via full `memcmp` to leave `cpu`
  completely unmodified, the first two-step-fallible-operation failure
  coverage in this project
- misdecode regression against FOUR shapes: a still-unimplemented
  source-mode-001 (An direct) shape, and THREE dual/triple non-
  collision proofs against R0025's plain indirect, R0029's
  postincrement, and R0033's predecrement `.L` read rows - the first
  Release needing a three-sibling check
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N` and every repetition reads the same address (An never changes)

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic), `am_cpu.h`,
`am_cpu.c`, and `CMakeLists.txt` (documentation/comment updates) show
a diff.

Total checks freshly enumerated by direct per-suite execution: 2616
across all twenty suites (770 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0037 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0037 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 35th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read16`/`read32`
unchanged, no new Memory primitive needed.

## A ground-truth source-transcription issue caught and corrected
during Gate 0

An initial WebFetch-mediated summary of Musashi's own opcode table
(`m68k_in.c`) produced a bit-pattern transcription that, when checked
position-by-position against this project's own already-verified
`0x2010`/`0x2080` anchors, was internally inconsistent (misaligned by
one or more character positions in the monospace-table-to-markdown
conversion). Rather than trust it, the raw source file was fetched
directly via `curl` and `grep`ped for the exact table rows, which both
confirmed the derivation AND resolved the apparent inconsistency (the
mismatch was a transcription artifact of AI-mediated markdown
conversion of a fixed-width table, not a wrong claim) - the same
"escalate to an independent, lower-noise source when a result seems
inconsistent" discipline already established in R0016 (EOR ambiguity)
and R0023 (bad WebFetch bit-layout table), applied here specifically
to a formatting/transcription failure mode rather than a factual one.
