# R0256 — Release-Specific Documentation

R0256 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: 24 more rows. Every handler body reuses two already-proven
mechanisms - R0255's own bit-number-word-first ordering (now genuinely
exercised for the first time) and ADDQ.B's own addressing computations
(R0230-R0240) - no new mechanism of its own.

## Why this Release finally closes the gap R0255's own documentation explicitly flagged

R0255 was scoped to ONLY the AI submode specifically because AI has no
addressing extension word of its own, meaning its own tests could not
distinguish "the bit-number word is read first, as Musashi's own
source requires" from "the implementation would have gotten the order
backward if a second extension word existed." That Release's own
documentation stated this limitation plainly, rather than letting AI's
own passing tests create false confidence. This Release's own DI/IX/
AW/AL submodes are the first with their own addressing extension
word(s), and are exactly the submodes needed to close that gap - the
Release Document's own "Next Release" section from R0255 named this
work explicitly, and this Release delivers it.

## Why the ordering-proof tests use mismatched numeric values, not natural-looking ones

A test using the SAME number for both the bit position and, say, a
displacement value (e.g. bit number `4` with displacement `4`) could
pass even if an implementation accidentally read the same extension
word for both purposes, or swapped the two reads - the coincidental
numeric overlap would mask the bug. Every DI/IX/AW/AL test in this
Release deliberately uses two DIFFERENT values (e.g. bit number `2`
with displacement `16`) specifically so that any ordering mistake
produces an OBSERVABLY WRONG result rather than an accidentally
correct one. This is a direct application of the same "use inputs that
positively rule out a plausible-looking wrong implementation"
discipline this project has followed since its own two-sided
X-independence tests (R0247's own ROL/ROR battery) - applied here to
an ordering claim specifically.

## Why this Release marks Bit Manipulation's own completion, and what that means going forward

With this freeze, `BTST`/`BCHG`/`BCLR`/`BSET` support both bit-number
sources (register, R0243/R0253/R0254; immediate, R0244/R0255/R0256)
across every data-alterable destination (Dn, R0243/R0244; all seven
Memory `<ea>` submodes, R0253/R0254/R0255/R0256). The only remaining
gap - BTST's own PC-relative control addressing - is narrow and
BTST-specific (it never writes back, so `(d16,PC)`/`(d8,PC,Xn)` are
valid sources for it alone, unlike BCHG/BCLR/BSET). This is recorded
explicitly in `CPU_MILESTONE_STATE.md`'s own "Known Architectural Gaps
Registry" so it is not silently forgotten now that the family's own
main body of work is complete.

See `specs/bit_manipulation_immediate_memory_ea_semantics.md` for the
full instruction-semantics treatment.
