# R0228 — Release-Specific Documentation

R0228 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Combining SUB.B/W Dn,Dn's own R0014
partial-width idiom with SUBQ's own R0227 quick-data-field extraction
is a data-flow/instruction-semantics detail (documented in
`specs/subq_semantics_bw.md`), not a dispatch-mechanism or
module-boundary change.

## Why TWO files needed correction this time, not one

R0226's own equivalent byte/word wave (ADDQ.B/W) only invalidated one
file's own regressions (`test_cpu_addq.c`, its own prior-Release
placeholder opcodes). R0228 invalidates TWO: `test_cpu_subq.c`'s own
placeholders (the expected, anticipated correction), AND
`test_cpu_addq.c`'s own INDEPENDENT SUBQ.B/W-shaped misdecode
regressions (`0x5300`/`0x5340`), which existed for a completely
different reason - proving ADDQ's own mask doesn't accidentally match
a SUBQ-shaped opcode, the symmetric counterpart to
`test_cpu_subq.c`'s own `OPCODE_ADDQ_L_REAL_SHAPE`-style
non-collision checks. This second consequence was not enumerated in
R0227's own Gate 0 "watch for a repeat Gate-4 surprise" note (which
only flagged the risk in the abstract) and was caught only when the
full `verify` target actually ran and produced two `[FAIL]`s in
`test_cpu_addq`'s own suite.

**Lesson for the next Release that adds a new mnemonic's own byte/word
wave**: any OTHER file that independently defines a "not yet
implemented, proves my own mask excludes this" regression using an
opcode shape from the mnemonic gaining new coverage is a candidate for
this same kind of cross-file invalidation. A `grep` across all test
files for the specific hex opcode values about to become real (not
just a general awareness that it *might* happen) is the more reliable
proactive check - attempted this Release via `grep -rn "0x5100\|0x5140"`
before writing any code, which caught `test_cpu_subq.c`'s own two
opcodes but NOT `test_cpu_addq.c`'s own `0x5300`/`0x5340` (a
DIFFERENT numeric encoding of the same underlying SUBQ.B/W concept,
since ADDQ's own regression used data field=1 while SUBQ's own used
data field=0/quick-data-8) - the grep needed to search for the
CONCEPT ("any SUBQ.B/W-shaped opcode, any data field") rather than one
specific hex literal to have caught both in advance.

## Why the byte-width "SUBQ to An" fact didn't need fresh Musashi research

Unlike ADDQ.B's own R0226 Gate 0 (which had to establish the "address
registers cannot hold byte quantities" fact for the first time in this
specific ADDQ/SUBQ context), SUBQ.B's own byte-width exclusion relies
on the SAME underlying hardware fact - it is a property of the `An`
register file itself, unrelated to which arithmetic operation is being
quick-added or quick-subtracted. Re-stated and re-confirmed via a
direct citation back to ADDQ.B's own finding, per this project's own
per-mnemonic re-verification discipline, but did not require an
independent Musashi lookup to establish the fact fresh.

See `specs/subq_semantics_bw.md` for the full instruction-semantics
treatment, including the test-authoring bug caught and fixed during
Gate 4 (narrow-width wraparound vs. full 32-bit subtraction in the
register-isolation tests).
