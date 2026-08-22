# R0289 — Release-Specific Documentation

R0289 introduces **no new ADR**. Two more `k_opcode_table` rows,
reusing BSR's/PEA's own already-established push/pop and A7-alias
idioms unchanged.

## Two real bugs, caught before any test existed - the value of hand-tracing before writing tests

This Release is a useful case study in catching correctness bugs
during implementation itself, rather than relying solely on tests to
surface them: both of this Release's own genuine implementation
mistakes (LINK's own missing unconditional A7 commit; UNLK's own
overwrite-instead-of-build-on-top-of ordering) were found by directly
hand-tracing what the DRAFT implementation would actually produce for
specific inputs, and in UNLK's own case, by writing a small standalone
debug harness to observe the real output against the hand-derived
expected value. Both fixes were made BEFORE `test_cpu_link_unlk.c`
was written at all - the finished test file's own 26 checks all
passed on the very first run, not because the implementation was
simple, but because the harder correctness work happened first,
deliberately, using the `An == A7` self-referential case as the
specific lens that exposes each bug most clearly.

## Why the `An == A7` case is the single most important test case in this Release

Both of this Release's own bugs, and the one significant real-hardware
subtlety (the LINK A7/UNLK A7 non-round-trip property), all stem from
the same root cause: when the register being LINKed/UNLKed IS A7, "An"
and "the current stack pointer" are not merely related, they are the
literal SAME underlying storage. Any implementation step that
independently computes "the new An value" and "the new A7 value" as
if they were separate quantities will get this case wrong unless it
correctly accounts for later steps observing earlier steps' own
mutations when they target the same storage. This is why this
Release's own Gate 0 research treated the `An == A7` case as the
central correctness question for both mnemonics, not a peripheral
edge case tacked on at the end.

## Choosing to document, not force, a round trip

A natural instinct when writing "LINK then UNLK" test coverage is to
assert a full round trip for every register, including A7, mirroring
BSR+RTS's and JMP+JSR's own already-established round-trip test
precedent. This Release's own implementation work deliberately
verified FIRST (via the same debug harness used to catch the UNLK
bug) whether `LINK A7,#0; UNLK A7` actually round-trips before writing
any test asserting that it does - and found that it genuinely does
not, for reasons rooted in real MC68000 architecture, not this
codebase's own implementation. The test file therefore documents this
property explicitly rather than either silently omitting the A7 case
or asserting something false about it.

See `specs/link_unlk_semantics.md` for the full instruction-semantics
treatment, including the complete step-by-step derivation for both
mnemonics and the full non-round-trip account.
