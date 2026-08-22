# R0310 — Release-Specific Documentation

R0310 introduces **a new ADR** — ADR-0010, the first since ADR-0009
(R0279). See `docs/adr/0010-address-error-group-0-exception-frame.md`
for the full context, alternatives considered, and consequences.

## The value of running `verify` immediately, before writing new tests

This Release's own change is unusual among this session's own work:
it modifies `am_cpu_execute_instruction`'s own single central choke
point, which every instruction in the entire codebase flows through.
Rather than write the new test file first and discover regressions
mixed in with new-check failures, the full `verify` target was run
IMMEDIATELY after the implementation change, before any new test
existed. This cleanly separated "does my new code work" from "did my
new code break something old" - the two failures that surfaced were
unambiguously pre-existing tests, not bugs in the new mechanism
itself, and were investigated and fixed before the new test file was
even started. This ordering - implement, verify immediately, THEN
write new tests - is a specific instance of this project's own
broader "verify what actually changed, don't assume" discipline,
applied here to change SCOPE (a central choke point) rather than to a
specific mechanical detail.

## A second-order lesson: real hardware constraints as regression discovery

The two regressions this Release found were not bugs in the addx/subx
mechanism itself - they were pre-existing test choices (arbitrary odd
PC values) that happened to be harmless in the absence of real
alignment enforcement. Introducing that enforcement for the first
time is, in a sense, applying real hardware's own constraints as a
retroactive correctness check against this codebase's own test suite
- a genuinely useful side effect of implementing Address Error at
all, beyond its own direct purpose.

## Scoping a "materially larger" ADR item down to its provable core

ADR-0009 flagged Address Error as disproportionately large for a
single Release. This Release's own core decision was choosing WHICH
slice to prove first: not an arbitrary subset of addressing modes,
but the ONE trigger (instruction fetch) that already funnels through
a single existing choke point, `am_cpu_execute_instruction`. This
kept the actual code change tiny (one check, one new primitive) while
still proving the entire genuinely-new part (the Group-0 frame shape)
completely and correctly - the same underlying principle CHK's own
R0298/R0299 split and MULU's/DIVU's own Dy,Dx-first pattern already
established, recognized here as applying to "how many call sites does
this touch" just as much as "how many addressing modes does this
support."

See `specs/address_error_instruction_fetch_semantics.md` for the full
frame derivation.
