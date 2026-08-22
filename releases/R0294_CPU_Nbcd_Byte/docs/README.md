# R0294 — Release-Specific Documentation

R0294 introduces **no new ADR**. Eight more `k_opcode_table` rows,
reusing R0293's own SBCD algorithm (minuend fixed at 0) and R0264's
own clean-write memory-form template.

## The extend family is now complete

With NBCD's own freeze, all six members of the MC68000 "extend"
family are implemented: `ADDX`/`SUBX` (R0292, binary arithmetic),
`ABCD`/`SBCD` (R0293, packed BCD arithmetic), `NEGX` (R0291, the
single-operand binary case), and now `NBCD` (the single-operand BCD
case). Every one of them shares the same two properties that made
this family worth treating as a unit across four Releases: the
incoming X flag consumed as a genuine computational input, and a
sticky Z flag reused via `set_negx_nz_flags` in five of the six
handlers' own final CCR update. This is the first complete instruction
family this milestone has closed out across more than two Releases.

## The third canary-opcode correction: a well-understood, not a surprising, event

This is the THIRD time this codebase has had to move its own
"legally-defined-but-undecoded" test canary because the Release
finally implementing that opcode arrived (R0018's own EOR.B
correction across `test_cpu_cmp.c`; R0280's own TRAP #0 correction
across two files when TRAP was made real; now R0294's own NBCD
correction). Unlike the first two occurrences, this one was NOT a
surprise discovered mid-Release: `CPU_MILESTONE_STATE.md` has flagged
NBCD's own eventual canary-opcode requirement explicitly since R0280,
anticipating this exact correction four Releases in advance. This is
the concrete payoff of the "run an exhaustive grep across the ENTIRE
test tree for the new opcode's own MATCH values BEFORE the first
`verify` attempt" discipline this codebase has followed since R0263 -
applied here not reactively, but as planned Gate 0 work.

The replacement canary, `TAS.B Dn` (`0x4AC0`), was chosen because its
own untouched opcode range was ALREADY documented in this codebase
(in `AM_CPU_OPCODE_TST_*`'s own doc comment, from the TST family's
own adjacency-hazard analysis) - selecting a REPLACEMENT canary is
itself now a small but real design decision each time this pattern
recurs, and this Release makes that choice explicit rather than
picking an opcode at random.

See `specs/nbcd_semantics.md` for the full instruction-semantics
treatment.
