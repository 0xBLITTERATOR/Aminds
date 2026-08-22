# R0288 — Release-Specific Documentation

R0288 introduces **no new ADR**. Fourteen more `k_opcode_table` rows,
reusing LEA's/PEA's own already-established control-addressing decode
mechanism and BSR's own already-established push mechanism unchanged.

## Why bundling JMP and JSR reflects an established pattern, not convenience

BSR+RTS (R0022) bundled a push mechanism with its own matching pop
mechanism. ILLEGAL+RTE (R0279) did the same for exception entry and
return. This Release bundles JMP and JSR for the analogous reason:
both share 100% of their own `<ea>`-computation shape, differing only
in one trailing step (plain pc assignment vs. push-then-assign). This
is not scope creep dressed up as precedent - the two mnemonics are
genuinely two small variations of the identical underlying mechanism,
and treating them as separate Releases would have meant re-deriving
and re-testing the same seven-form addressing ladder twice for no
architectural reason.

## JMP's own mechanism required recognizing a combination, not inventing one

Neither of JMP's own two structural pieces - LEA's own `<ea>`
computation, or the branch handlers' own "assign pc directly" shape -
is new. What made JMP itself new was recognizing that no prior
instruction had combined them: every existing user of the "assign pc
directly" shape (BRA/Bcc/BSR) computes its own jump target from a
PC-relative displacement, never from a general `<ea>`. This Release's
own Gate 0 explicitly named this combination, rather than treating
JMP as an unprecedented instruction requiring fresh design.

## JSR's own push mechanism: a correctness distinction verified, not assumed

A surface reading might treat `am_cpu_raise_exception`'s own stack
push and JSR's own stack push as interchangeable, since both push a
4-byte value onto "the stack." This Release's own Gate 0 verified
directly (by reading `am_cpu_raise_exception`'s own doc comment) that
they are NOT interchangeable: the exception primitive explicitly
targets `ssp` regardless of current privilege mode (since an
exception raised from user mode must still land on the supervisor
stack), while JSR - an ordinary subroutine call - must target
whichever stack is CURRENTLY active. Conflating the two would have
silently broken JSR's own behavior in User mode. This distinction is
recorded explicitly in both the header doc comment and here, so a
future reader is not tempted to "simplify" by reusing the exception
primitive's own push logic.

## Two test-data bugs, the same recurring lesson

This Release's own first test run caught two bugs, both in test data
addressing choices, not instruction logic: an `ssp` value exceeding
Memory's own 1024-byte range, and a target address sitting exactly at
that same 1024-byte boundary that one specific test (the round trip)
actually dereferenced while every other test in the file only ever
assigned to `pc` without fetching from it. This is the same class of
mistake R0279's own `test_cpu_exception.c` first authoring pass made
(and corrected) earlier in this project's history - worth restating
here since it recurred: any address used as a genuine fetch/read/
write target (not merely assigned to a register and left alone) must
be checked against Memory's own `AM_MEMORY_INTERIM_SIZE` bound, not
just treated as "a plausible-looking hex value."

See `specs/jmp_jsr_semantics.md` for the full instruction-semantics
treatment.
