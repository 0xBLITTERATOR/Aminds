# R0055 — Release-Specific Documentation

R0055 introduces **no new ADR** — the 50th consecutive Release
reaching this determination (after R0006 through R0054), reasoned
fresh against Manifest §7.5's actual bar despite combining two
previously-separate complexities in one handler for the first time.

## Why combining R0041's index decode with R0053's PC-relative base
still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`read32`, both already existing.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

R0041 already proved the brief-extension-word decode and three-term
sum; R0053 already proved `cpu->pc + 2` as a valid arithmetic base.
This Release composes those two ALREADY-PROVEN mechanisms at the
data-flow level (substituting one already-verified base expression for
another already-verified base expression inside an already-verified
three-term sum) — a data-flow-level composition, not a new subsystem
relationship or dispatch shape.

## The genuinely new fact, verified not assumed: does the base value
still hold with an index present?

It would have been easy to assume R0053's own `cpu->pc + 2` base
transfers unchanged to PC-relative Indexed addressing merely because
both are "PC-relative" — but this project's own standing discipline
requires checking the actual facts per mechanism. This was resolved by
reading Musashi's own `m68ki_get_ea_pcix` C implementation directly:
it calls the same `m68ki_get_ea_ix` function R0041's own handler is
grounded in, passing `REG_PC` by value — captured before the extension
word's own read advances it, independently confirming the identical
base-capture pattern R0053 already found in `m68ki_get_ea_pcdi`, from
a second, separate Musashi function.

## The second structurally read-only mechanism in this project

Confirmed via Musashi's own opcode table (checked for the absence of
any `move ... pcix d`-shaped destination row, and the absence of the
destination legend letter `x`) that PC-relative Indexed addressing
cannot be a destination `<ea>` on real MC68000 hardware, for the
identical Motorola-PRM reason as R0053's own `pcdi` finding — confirmed
fresh via the table rather than assumed to transfer.

See `specs/move_pcix_dn_semantics.md` for the full instruction-
semantics treatment, including the Musashi source excerpts that
resolved both the "does the base transfer" and "is there a write
direction" questions.
