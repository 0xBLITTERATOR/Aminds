# R0283 — Release-Specific Documentation

R0283 introduces **no new ADR**. `MOVE An,USP`/`MOVE USP,An` are a
named, anticipated extension of ADR-0009's own primitive via R0281's
own privilege-check helper — the same "no new ADR" posture R0280/
R0281/R0282 all took for their own extensions.

## Why only two of the five real MOVE-SR/CCR/USP forms, and why these two first

A dedicated Gate 0 background research pass confirmed the real
MC68000's own `MOVE to/from SR/CCR/USP` family has five distinct
forms, and that this codebase has never built a shared
effective-address dispatcher — every addressing form anywhere in this
codebase is its own copy-adapted handler (confirmed by reading the
MOVEA/CLR/NOT families directly). Three of the five forms (`MOVE
<ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR`) would each require this
kind of general `<ea>` decoding work; the remaining two (`MOVE
An,USP`, `MOVE USP,An`) require none at all - pure register-to-
register. This Release implements exactly the two that require no new
addressing-mode machinery, deferring the other three to their own
future Releases.

This split is not arbitrary conservatism - it follows direct
precedent already established in this codebase's own history: R0268
and R0282 split the CCR-immediate and SR-immediate forms of ANDI/ORI/
EORI into separate Releases despite differing by exactly ONE encoding
bit and sharing near-identical handler bodies. If a one-bit difference
was enough to warrant separate Releases there, five structurally
different forms (differing not just in encoding but in fundamental
mechanism - general `<ea>` decoding vs. pure register-to-register)
warrant it even more clearly here.

## The `usp`-vs-A7-alias distinction: a real correctness boundary, not a style note

`am_cpu_get_a7`/`am_cpu_set_a7` (R0022) answer "what does A7 CURRENTLY
mean" - correct for resolving A7 as a general operand anywhere else in
this codebase. `MOVE An,USP`/`MOVE USP,An` ask a categorically
different question: "what is the value of the register EXPLICITLY
NAMED usp, independent of what A7 currently aliases to." Using the
alias helpers here instead of `cpu->usp` directly would have been a
real bug, not a style choice - it would have silently broken the
instruction's own defined behavior in exactly the cases these
instructions exist to handle (moving values between usp and a general
An while in Supervisor mode, where usp and the A7 alias are, by
definition, DIFFERENT registers). This distinction is documented
explicitly in the header doc comment, the source-adjacent doc
comment, and `specs/move_usp_semantics.md`, so a future reader
encountering `am_cpu_get_a7`/`set_a7` elsewhere doesn't assume they
apply here too.

## Why `reg==7` needed no new logic — verified, not assumed

A tempting (wrong) instinct when handling "usp is special" logic is to
assume the An-side register resolution needs special-casing too. Gate
0 research confirmed this is unnecessary: since the privilege check
has already succeeded by the time either handler's own body runs,
Supervisor is GUARANTEED set at that point, so the EXISTING
`read_address_register`/`write_address_register`'s own `reg==7`
resolution already produces the correct real-hardware result (`ssp`)
with zero modification needed. This was reasoned through explicitly
from the call site's own guaranteed precondition, then confirmed by a
dedicated test per direction - not assumed and left unverified.

## What this Release does NOT close

`MOVE <ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR` remain entirely
unimplemented. See the Release Document's own Section 15 ("Next
Release") for the recommended ordering and the specific open question
(CLR's own discarded-read bus quirk) flagged for `MOVE SR,<ea>`'s own
future Gate 0. See `specs/move_usp_semantics.md` for the full
instruction-semantics treatment of what this Release DOES implement.
