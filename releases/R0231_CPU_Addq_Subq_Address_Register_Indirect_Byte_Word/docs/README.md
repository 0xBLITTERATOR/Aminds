# R0231 — Release-Specific Documentation

R0231 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Combines R0230's own `<ea>`
read-modify-write shape with R0226's/R0228's own Dn-direct byte/word
partial-width CCR idiom — a data-flow/instruction-semantics matter
(documented in `specs/addq_subq_ai_semantics_bw.md`), not a
dispatch-mechanism or module-boundary change.

## This closes Address Register Indirect entirely for both mnemonics

With R0231's own freeze, Address Register Indirect is the FIRST of
ADDQ's/SUBQ's own seven expected `<ea>` mechanisms to reach 100%
completion at all three sizes — mirroring EOR's own R0211-R0212
closure of this identical mechanism exactly (two Releases:
establishment at `.L`, then a byte/word second wave). Six mechanisms
remain: Postincrement, Predecrement, Displacement, Indexed, Absolute
Short, Absolute Long.

## Why zero cross-file corrections were needed this time

R0229's own two corrections and R0230's own one correction both arose
because a PRIOR Release had defined a "not yet implemented" regression
opcode that happened to numerically coincide with this Release's own
new real encoding. This Release's own new opcode values (`0x5010`,
`0x5050`, `0x5110`, `0x5150`) are genuinely NEW bit patterns that no
prior Release had any occasion to reference — R0230 only established
the `.L`-shaped `<ea>` opcodes (`0x5090`/`0x5190`), and no test file
speculatively encoded the byte/word `<ea>` shapes in advance the way
`test_cpu_addq.c`'s own R0225-era placeholders did for the Dn-direct
byte/word wave. The proactive `grep` check still ran (continuing the
discipline established at R0229/R0230), and its empty result is itself
meaningful evidence the check is doing real work, not just producing
findings by chance.

See `specs/addq_subq_ai_semantics_bw.md` for the full instruction-
semantics treatment.
