# R0229 — Release-Specific Documentation

R0229 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. The new mechanism (a completely
flag-untouched write, and a full-32-bit update regardless of size
field) is entirely a data-flow/instruction-semantics matter
(documented in `specs/addq_subq_an_semantics.md`), not a
dispatch-mechanism or module-boundary change: no existing
architectural boundary moves. ADR-0005 (CPU↔Memory direct call) is
unaffected. ADR-0006 (execution stays a CPU-local primitive) is
unaffected. State ownership (Manifest Sec 15.6) is unaffected - the
quick-data operand and the An register both stay inside `am_cpu_t`.

## Why four handlers, not one shared function

`handle_addq_w_an` and `handle_addq_l_an` compute identically (see
`specs/addq_subq_an_semantics.md`), and the same is true of
`handle_subq_w_an`/`handle_subq_l_an`. A single shared/parameterized
handler was considered and rejected: this project has never had two
table rows share a function pointer, and introducing that pattern now
- for the first time, with only two immediate callers per mnemonic -
would be speculative structural surface ahead of a genuine need
(Manifest Sec 4.6). Four short, independent, self-documenting
functions is not meaningfully more code than one parameterized
function plus the parameterization machinery, and it keeps this
Release consistent with every prior Release's own convention.

## Why word and long were bundled into one Release, breaking the established `.L`-then-`.B/W` sequencing

Every prior ADDQ/SUBQ Release (R0225/R0226, R0227/R0228) isolated `.L`
first, then added `.B/W` as a genuine "second wave" - because those
narrower sizes computed GENUINELY DIFFERENTLY (partial-width reads/
writes, narrower CCR arithmetic). Here, confirmed via direct Musashi
inspection, `.W` and `.L` compute IDENTICALLY for the An-destination
form. Splitting them into two Releases would not have isolated a
"new mechanism" the way R0010's own ADD.L-alone-first Release did -
it would have been two Releases implementing the exact same logic
twice, with the only difference being which table row dispatches to
it. Bundling them is the more honest reflection of what's actually
happening, not a shortcut.

## Why the proactive cross-file check happened at Gate 0, not Gate 4 this time

R0228's own two Gate-4-caught corrections (one anticipated, one not)
prompted an explicit process change for this Release: before writing
any code, `grep` across every test file for opcode shapes the new work
would make real - by CONCEPT, not just specific hex literals. This
found and fixed all four affected tests (two files × two forms each)
as part of the SAME commit that introduces the new mechanism, rather
than as a follow-up correction discovered by a failing `verify` run.
This is the direct, concrete application of the lesson R0228's own
milestone-doc entry flagged for "the next Release that adds a new
mnemonic's own byte/word wave" - generalized here to "the next Release
that makes any previously-excluded opcode shape real."

See `specs/addq_subq_an_semantics.md` for the full instruction-
semantics treatment, including the genuinely new "CCR completely
untouched" and "full 32-bit update" structural findings.
