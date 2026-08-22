# R0282 — Release-Specific Documentation

R0282 introduces **no new ADR**. `ANDI/ORI/EORI #imm,SR` are a named,
anticipated extension of ADR-0009's own primitive, reached via
R0281's own privilege-check helper — the same "no new ADR" posture
R0280/R0281 both took for their own extensions.

## Two deferrals closed at once, both explicitly named in advance

R0268's own doc comment recorded exactly why the SR forms were
excluded at the time ("this codebase has ZERO privilege-checking...
machinery anywhere... Deferred together with that future work") and
R0281's own doc comment for `enforce_supervisor_or_raise_privilege_
violation` explicitly named "ANDI/ORI/EORI #imm,SR" as the anticipated
second-caller extension point. This Release closes both threads:
neither deferral was rediscovered by surprise, both were tracked
forward from the Release that created them to the Release that closes
them - the same discipline `CPU_MILESTONE_STATE.md`'s own "Next
Release" sections have applied throughout this session.

## Why the privilege-check helper was deliberately NOT promoted to the header

Gate 0 research suggested promoting `enforce_supervisor_or_raise_
privilege_violation` to a shared `am_cpu.h` declaration, since R0281's
own doc comment used exactly that language ("promote... if a second
privileged instruction is ever implemented"). This Release makes a
different, deliberate call: keep it file-local `static`. All four
call sites (`handle_rte` plus the three new SR handlers) live in the
same translation unit. Adding a header declaration for a function
with zero external callers would be speculative generality this
project's own engineering discipline argues against - "promote when a
second caller is implemented" is naturally satisfied by simply adding
more callers within the same file, not by necessarily also widening
the function's own visibility. If a future Release implements a
privileged instruction in a DIFFERENT translation unit, promotion
becomes genuinely necessary then, not before.

## Why the encoding derivation is trustworthy despite being a single-bit diff

A single-bit encoding difference (CCR vs SR forms differing only in
bit 6) is exactly the kind of subtle detail that's easy to get wrong
silently - a one-bit transcription error would produce a plausible-
looking but wrong MATCH value that might not be caught by any
existing test. This Release's own derivation was cross-checked twice:
once against the Motorola manual's own documented SR encodings, and
once again by direct comparison against this codebase's own already-
frozen, already-tested CCR MATCH values, isolating the exact bit that
differs. Both cross-checks agree, and the resulting values were also
grep-checked for collision before any code was written.

## The self-demotion behavior, documented not hidden

`ANDI #imm,SR` clearing Supervisor while running IN Supervisor mode
is real, valid MC68000 behavior - not a hazard requiring special
handling, since every already-Supervisor-bit-driven mechanism in this
codebase (the A7 alias) already reads the bit fresh on each use. A
dedicated test confirms the handler does not incorrectly guard against
this, since it would be a natural (if wrong) instinct to add such a
guard.

See `specs/immediate_sr_semantics.md` for the full instruction-
semantics treatment.
