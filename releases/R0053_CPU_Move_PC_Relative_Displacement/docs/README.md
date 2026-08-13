# R0053 — Release-Specific Documentation

R0053 introduces **no new ADR** — the 48th consecutive Release
reaching this determination (after R0006 through R0052), reasoned
fresh against Manifest §7.5's actual bar despite introducing a
genuinely new address-computation input (the program counter itself).

## Why using `cpu->pc` as an arithmetic base still doesn't need a new
ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`read32`, both already existing.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

`cpu->pc` was already being READ by every prior handler (for its own
extension-word fetch at `pc+2`) — this Release is the first to also
use that same value as an ARITHMETIC BASE for an effective-address
computation, rather than only as a Memory-access location. This is
instruction semantics (a genuinely new addressing-mode's own real
behavior), not a new CPU-Memory interaction shape or dispatch
mechanism.

## The genuinely new fact, verified not assumed

Which `pc` value real MC68000 hardware uses for PC-relative addressing
is a fact that could easily have been gotten wrong by analogy alone
(e.g. assuming "address after the opcode" the way most of this
project's own prior base-plus-displacement computations work). This
was resolved by reading Musashi's own `m68ki_get_ea_pcdi` C
implementation directly — `REG_PC` is captured before the extension-
word read advances it, confirming the base is the extension word's own
address (`cpu->pc + 2` in this project's own convention), not the
opcode's own address and not the address after the extension word.

## The first structurally read-only mechanism in this project

Confirmed via Musashi's own opcode table (checked for the absence of
any `move ... pcdi d`-shaped destination row) that PC-relative
addressing cannot be a destination `<ea>` on real MC68000 hardware.
This Release's own docs state this explicitly, rather than silently
tracking "write direction: not yet implemented" the way every prior
mechanism's own gap-registry entry did — the write direction for this
mechanism will never exist, permanently, by real hardware
construction.

See `specs/move_pcdi_dn_semantics.md` for the full instruction-
semantics treatment, including the Musashi source excerpt that
resolved the "which pc" question.
