# Docs — R0176

## No new ADR

Reasoned fresh — the thirty-third consecutive Release in AND's own
fresh sub-streak (53rd overall since R0123's own ADR-0008):

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The byte-size quirk (16-bit read masked to the low byte) is reused
  directly from ADD's own R0086/MOVE's own R0058 finding, re-verified
  rather than re-derived — instruction semantics specific to how real
  MC68000 hardware fetches extension words, not a new CPU-Memory
  interaction shape (ADR-0005, still just `am_memory_read16`).

No genuinely new architectural pattern is introduced.

## MAJOR MILESTONE THIS RELEASE ESTABLISHES

With this Release, AND's own entire addressing-mode surface reaches
100% completion at every size — all ten mechanisms (plain Address
Register Indirect, Postincrement, Predecrement, Displacement, Indexed,
Absolute Short, Absolute Long, PC-relative Displacement, PC-relative
Indexed, Immediate), every size each supports, both directions where
real hardware has one. This is the FOURTH of the CPU Architecture
milestone's own multi-mnemonic `<ea>` surfaces to close entirely,
after MOVE's own (R0025-R0058), ADD's own (R0059-R0086), and SUB's own
(R0087-R0122) — marked explicitly in `CPU_MILESTONE_STATE.md`, not
requiring any new ADR.

See `specs/and_imm_dn_semantics_bw.md` for the full instruction-
semantics treatment.
