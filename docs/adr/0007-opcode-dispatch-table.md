# ADR-0007: Introducing the {mask, match, handler} Opcode Dispatch Table

**Status:** Accepted — **AMENDED by ADR-0018** (2026-08-24, ratified
by Francesco in the same instruction that ratified ADR-0018). The table
itself, its `(mask, match, handler)` row shape and its exactness
property are UNCHANGED and remain in force. Two things are superseded:
the **linear first-match scan** (replaced by a direct index derived
from this same table — the table stays the single source of truth), and
the Future Implications expectation below that "every new instruction
adds exactly one row and one static handler", which ADR-0017 had
already stretched to many rows behind one handler.

The revisit trigger this ADR pre-registered — *"if/when the table's
size or decode-dimension count makes linear scan a genuine
constraint"* — was **discharged** by ADR-0018 with a measurement: at
1,394 rows the scan was 95-98% of execution time.
**Release:** R0005_CPU_Instruction_Decoding
**Date:** 2026-08-09

## Context

R0004's `specs/cpu_instruction_cycle.md` explicitly declined a dispatch
table for its single exact-match opcode (NOP), and explicitly named
the trigger for revisiting it: "The table becomes justified the moment
a second opcode needs decoding." R0005 decodes MOVEQ, whose encoding
requires mask/pattern matching (`opcode & 0xF100 == 0x7000`) — a
structurally different comparison shape than NOP's plain equality.
Writing NOP and MOVEQ as two sequential, differently-shaped `if`
statements inline in `am_cpu_execute_instruction` would itself be the
inconsistency Manifest Sec 4.6 warns against — not the presence of a
table, but the absence of one where two genuinely different comparison
idioms would otherwise sit side by side ad hoc. It is specifically the
*shape* mismatch (equality vs. mask-and-compare), not merely "opcode
count >= 2" in the abstract, that crosses R0004's stated threshold: a
second exact-match-only opcode would not have forced this.

## Alternatives Considered

- **Two sequential if-statements**, one equality, one mask-compare.
  Rejected: duplicates dispatch logic inline per opcode, grows
  unboundedly and non-uniformly with every future instruction, and
  does not honor the threshold R0004's own spec pre-registered.
- **{mask, match, handler} table, linearly scanned.** Chosen.
- **Heavier generalization now** (e.g. a nibble-indexed jump table, a
  generated decoder). Rejected: two rows do not justify it — the same
  "nothing yet to generalize" reasoning ADR-0004/0005 applied to the
  Machine Bus question. Revisit only if/when table size or a new
  decode dimension (e.g. addressing-mode sub-decoding beneath a
  matched top-level opcode) makes linear scan a genuine constraint.

## Decision

`am_cpu.c` gains a private `am_cpu_opcode_entry_t {mask, match,
handler}` type and a private `static const` table (`k_opcode_table`).
`am_cpu_execute_instruction`'s decode/execute step becomes: fetch, then
linearly scan the table for `(opcode & mask) == match`, then call the
matching handler. Both entries — NOP as `mask=0xFFFF` exact match,
MOVEQ as `mask=AM_CPU_OPCODE_MOVEQ_MASK`/`match=AM_CPU_OPCODE_MOVEQ_MATCH`
— share one handler signature:
`am_status_t (*)(am_cpu_t*, const am_memory_t*, uint16_t opcode)`.

## Rationale

The uniform handler signature is a mechanical consequence of using a
homogeneous function-pointer array in C, not a discretionary
generalization ahead of need (Manifest Sec 4.6): `opcode` is exercised
immediately by `handle_moveq` in this exact Release, not reserved for
a hypothetical future one. `memory` stays `const`, matching
`am_cpu_execute_instruction`'s own still-unchanged public signature —
it changes only when a real memory-writing instruction arrives, for
every handler at once, deliberately, not now. `handle_nop` ignores its
unused `memory`/`opcode` parameters via `(void)` casts; its body is
byte-identical to the inline logic it replaces, making this a pure
refactor of NOP's behavior, not a change to it.

## Consequences

- `am_cpu_execute_instruction`'s public signature and NOP's real
  behavior are unchanged — regression-checked by zero edits to
  `tests/machine/test_cpu_instruction_cycle.c`, whose 26 existing
  checks continue to pass unmodified.
- Adding opcode N+1 becomes "one table row + one static handler," not
  a bespoke new `if`/`else if` arm with its own ad hoc comparison
  shape.
- The dispatch machinery (`am_cpu_opcode_entry_t`, `k_opcode_table`,
  `handle_nop`, `handle_moveq`, `set_nz_flags`) stays entirely private
  to `am_cpu.c`. Only the mask/match *constants that document real
  MC68000 encodings* (`AM_CPU_OPCODE_MOVEQ_MASK`/`MATCH`) are public,
  mirroring `AM_CPU_OPCODE_NOP`'s existing precedent.
- `am_machine.c`/`am_machine.h` remain untouched (verified: empty
  `git diff`), consistent with ADR-0006.

## Future Implications

Revisit if/when the table's size or decode-dimension count (e.g. a
matched top-level opcode needing its own addressing-mode sub-decode)
makes linear scan or a flat table a genuine constraint — not before.
Until then, every new instruction this project decodes is expected to
add exactly one row and one static handler function to this same
table, keeping decode dispatch centralized and uniform.
