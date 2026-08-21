# R0253 — Release-Specific Documentation

R0253 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Each handler body reuses two already-proven
mechanisms - Bit Manipulation's own register-bit-number source
(R0243) and Memory `<ea>` Address Register Indirect access (ADDQ's own
R0230) - combined for the first time, not a new mechanism of its own.

## Why this Release moved off Shift/Rotate, and what "batch aggressively / scope conservatively" meant here

With R0252's own freeze, the entire Shift/Rotate family (quick-count
and register-count, all eight mnemonics) reached 100% completion.
Rather than continue deeper into Shift/Rotate's own remaining
byte/word forms while that family's own patterns were freshest, this
Release's own Gate 0 research (consulting Musashi's own Bit
Manipulation handlers alongside ADDQ's/SUBQ's own already-frozen
Memory `<ea>` handlers) found that Bit Manipulation's own Memory
destination forms combine TWO fully-proven mechanisms with essentially
no new architecture between them - the ideal candidate for the
Optimization Protocol's own "batch aggressively when a pattern is
proven" guidance, since almost nothing here required genuine
re-derivation beyond the modulo-8 bit-number formula. Scoping to just
ONE addressing submode (Address Register Indirect) per this Release,
rather than all seven `<ea>` submodes at once, follows the
complementary "scope conservatively" half of the same Protocol -
matching ADDQ's/SUBQ's own R0230 precedent of opening a Memory `<ea>`
family with its own simplest submode first, before batching the
remaining submodes once THIS submode's own dispatch and failure-path
mechanics are confirmed correct.

## Why BTST's own new fallible operation mattered enough for its own dedicated test

Every prior BTST Release (R0243 Dn form, R0244 immediate-bit-number
form) either touched no Memory at all (R0243) or only read an
extension word whose own address is always `pc + 2` (R0244, a
different address class from a general `<ea>` computation). R0253 is
the first Release where BTST's own destination itself can be an
arbitrary, potentially-invalid Memory address - the same kind of
failure ADDQ's own `<ea>` Releases have handled since R0230, but new
territory specifically for THIS mnemonic. Testing it explicitly (not
merely trusting that reusing `am_memory_read8` "just works" because
other handlers already use it correctly) confirms BTST's own handler
correctly propagates the read's own failure status without touching
any CPU state, matching this project's own "commit only after every
fallible step succeeds" discipline.

## Why the CMake echo-string fix reused, rather than rediscovered, a documented project lesson

The literal-parenthesis shell-interpretation issue this Release hit
while wording the `verify` target's own echo strings for `Dn,(An)` is
the SAME class of bug R0241 already diagnosed and fixed for `<ea>`
(there, angle brackets triggered shell input redirection; here,
parentheses triggered a shell syntax error). Recognizing the pattern
immediately and rewording to avoid special shell characters entirely -
rather than re-diagnosing from scratch - kept this Release's own Gate
4 turnaround fast.

See `specs/bit_manipulation_memory_ai_semantics.md` for the full
instruction-semantics treatment.
