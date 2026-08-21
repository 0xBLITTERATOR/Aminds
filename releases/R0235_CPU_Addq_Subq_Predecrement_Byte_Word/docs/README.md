# R0235 — Release-Specific Documentation

R0235 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Combines R0234's own decrement-before-
access shape with R0233's own PI byte/word partial-width CCR idiom -
a data-flow/instruction-semantics matter (documented in
`specs/addq_subq_pd_semantics_bw.md`), not a dispatch-mechanism or
module-boundary change.

## This closes Predecrement entirely for both mnemonics

With R0235's own freeze, Predecrement is the THIRD of ADDQ's/SUBQ's
own seven expected `<ea>` mechanisms to reach 100% completion at all
three sizes — mirroring EOR's own R0215-R0216 closure of this
identical mechanism exactly. Four mechanisms remain: Displacement,
Indexed, Absolute Short, Absolute Long.

## Why the address-collision lesson from R0234 was applied proactively here

R0234's own docs flagged explicitly that "R0235's own Gate 0" should
watch for the same address-collision risk. This Release acted on that
flag directly: before writing a single test, every opcode address was
confined to one range (`0x2B0`-`0x360`) and every data address to a
separate, non-overlapping range (`0x3D0`+), with enough headroom
between them that even the largest single operand (a 32-bit word, not
used at byte/word width but planned for conservatively) could never
reach back into the opcode range. This produced zero test-authoring
bugs, in contrast to R0234's own reactive discovery-and-fix cycle -
concrete evidence that a lesson flagged in one Release's own docs and
actually read at the next Release's own Gate 0 changes the outcome,
not just the paperwork.

See `specs/addq_subq_pd_semantics_bw.md` for the full instruction-
semantics treatment.
