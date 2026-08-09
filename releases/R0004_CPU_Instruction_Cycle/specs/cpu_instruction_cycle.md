# Technical Specification — CPU Instruction Cycle
Release: R0004_CPU_Instruction_Cycle

## Objective
Define the fetch/decode/execute division of responsibility this
Release establishes, its PC-advance semantics, and why a direct opcode
comparison is used instead of a dispatch table.

## Division of responsibility

**Fetch** reads the 16-bit opcode word at the CPU's current `pc` into
a local variable, via `am_memory_read16`, without modifying `cpu->pc`
at that point. Fetch's only job is to obtain the bit pattern to be
decoded; it commits nothing.

**Decode** identifies which instruction the fetched opcode word
represents. In this Release: either "it is `AM_CPU_OPCODE_NOP`
(0x4E71)" or "it is not." Decode commits nothing either — it only
classifies.

**Execute** performs the instruction's documented semantic effect (for
NOP: none) and is the point where `cpu->pc` is committed to its new
value: `pc_before + 2 + (2 × number of extension words this specific
instruction consumes)`. For NOP that count is zero by definition (NOP
is a single opcode word with no extension words, no operands), so `pc`
advances by exactly 2.

This division — fetch obtains the opcode only; each instruction's own
execute logic is responsible for fetching whatever further words *it
specifically* needs, and for the final `pc` commit — is stated
precisely now so it still makes sense once a future Release decodes an
instruction with extension words (e.g. `MOVE #imm,D0`). This Release
deliberately does not build a generic "operand-length table" or a
generic extension-word-fetching helper: NOP has zero extension words,
so there is nothing yet to generalize (Manifest Sec 4.6).

## Non-partial-update discipline

On an unrecognized opcode, `pc` is **not** advanced and no other CPU
state changes. `am_cpu_execute_instruction` either fully commits one
recognized instruction's complete effect (including its `pc` advance)
or has no effect at all — mirroring the non-partial-update discipline
`am_cpu_reset` already established in R0003.

## Why direct comparison, not a dispatch table

The decode step in this Release is a single `if (opcode ==
AM_CPU_OPCODE_NOP)`, not a `{mask, match, handler}` table. This
matches the project's established precedent:

- ADR-0004 declined a Machine Bus because "there is nothing yet for a
  bus to mediate" — one caller, one callee, nothing to arbitrate.
- ADR-0005 applied the same logic to the CPU's first real Memory
  access: direct call, not a mediating abstraction.
- R0003's `cpu_register_model.md` declined `am_cpu_get_a7`/`set_a7`
  for the identical reason: no caller, no test, speculative ahead of
  need.

A dispatch table's purpose is generalizing across *multiple* concrete
cases. With exactly one decoded opcode, every piece of table machinery
(mask/match loop, not-found fallthrough convention) would be
unexercised generality built for hypothetical future opcodes —
precisely what Roadmap Sec 10 ("Incremental Progress — one new
architectural concept per Release") and Manifest Sec 4.6 caution
against. The direct-comparison form is also more honest about this
Release's real scope: it tells a future reader unambiguously "one
opcode, nothing generalized yet," where a one-row table might imply
the mechanism is already proven at scale.

The table becomes justified the moment a *second* concrete opcode
needs decoding — the same threshold ADR-0004/0005 used ("the first
Release that gives X a real reason...").

## Known Architectural Gaps

- **Odd-`pc` (Address Error) checking.** Real MC68000 hardware raises
  an Address Error exception on an odd-address word/long access.
  `am_memory_read16`/`write16` perform no such check, extending the
  same gap R0003 already documented for the 32-bit accessors and the
  RESET vector reads. This was explicitly re-evaluated during this
  Release's planning: a proposal to add
  `if ((address % 2) != 0) return AM_ERROR_INVALID_ARGUMENT;` was
  considered and rejected. Reasoning: real hardware responds to a
  misaligned access with a genuine Address Error *exception* (a trap,
  dispatched through the vector table to a handler) — silently
  returning `AM_ERROR_INVALID_ARGUMENT` would not model that. It would
  reuse the same generic status already used for NULL pointers and
  range errors to also mean "hardware alignment fault," conflating an
  Aminds-side interim gap with real hardware behavior — exactly the
  mistake this Release's `AM_ERROR_OPCODE_NOT_IMPLEMENTED` (as opposed
  to "Illegal Instruction") was designed to avoid, on the opcode side.
  It would also be code that has to be torn out and replaced once the
  real exception/vector-table mechanism exists.
- **This gap now has two entry points, not one.** `am_cpu_reset`
  (R0003) never validates the parity of the SSP/PC it reads from the
  reset vector at addresses 0/4. If a test (or, eventually, real
  Kickstart data) seeds a malformed reset vector with an odd PC,
  `am_cpu_execute_instruction` would receive that odd `pc` on its very
  first call. This is the same underlying deferred gap surfacing at a
  second call site, not a new, separate one — both remain deferred
  together, to be resolved when the general exception/vector-table
  mechanism is built.
- **Bus cycle timing.** NOP's real 4-clock-period execution time (see
  `nop_semantics.md`) is documented but not modeled — this Release
  reproduces only NOP's correct end state (Functional Accuracy — see
  `accuracy_classification.md`).
