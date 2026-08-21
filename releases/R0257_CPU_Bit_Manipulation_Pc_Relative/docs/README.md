# R0257 — Release-Specific Documentation

R0257 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Every handler body reuses two already-
proven mechanisms — LEA's/PEA's own PC-relative base-address formula
(R0241/R0242) and BTST's own immediate-bit-number-word-first ordering
(R0255/R0256) — combined for the first time, not a new mechanism of
its own.

## Why this Release is BTST-only

PC-relative addressing is read-only on real 68000 hardware. `BCHG`/
`BCLR`/`BSET` always write their destination — that is the entire
point of a bit-modify instruction — so none of the three can ever
legally target `(d16,PC)`/`(d8,PC,Xn)`. `BTST` alone only reads.
Confirmed directly from Musashi's own `btst,8,r`/`btst,8,s` reference
handlers, which are generic templates instantiated across every valid
addressing mode including PC-relative — no equivalent instantiation
exists for `bchg`/`bclr`/`bset`. This was verified before writing any
code, not assumed from the mnemonic's name alone.

## Why the immediate form's own base address needed genuine re-derivation, not reuse of the register form's own convention

Every PC-relative addressing mode this codebase had implemented before
this Release (LEA, PEA, and now BTST's own register form) had at most
ONE leading extension word before the PC-relative displacement/index
word itself — so "base = the address of the extension word actually
used" and "base = `pc + 2`" happened to coincide every time. BTST's
own immediate form breaks that coincidence for the first time: its own
bit-number extension word sits at `pc + 2`, ahead of the displacement/
index word, which is pushed out to `pc + 4`. Naively copying the
register form's own `base = pc + 2` would have been a subtle, easy
mistake — the destination address would be off by exactly one
extension word's width, in a way that could look superficially
plausible without careful checking.

This Release re-derived the correct offset from Musashi's own
`m68ki_get_ea_pcdi`/`m68ki_get_ea_pcix` source directly, BEFORE writing
any handler code — the same "re-derive, don't assume" discipline this
project has applied at every genuinely new architectural junction
(e.g. R0249-R0252's own re-derivation of each Shift/Rotate mnemonic's
own CCR shape rather than assuming symmetry with its own quick-count
sibling, or R0255's own honest documentation of what its own scope
could NOT yet prove). The derivation and its own supporting Musashi
excerpt are recorded in full in
`specs/bit_manipulation_pc_relative_semantics.md`.

## Why the test design uses deliberately mismatched numeric values for the immediate form

Same discipline R0255's/R0256's own ordering-proof tests established:
a test using the SAME number for the bit number and the displacement/
index could pass even if the base-address offset were wrong by
exactly one extension word, since the two possible (correct and
incorrect) addresses could coincidentally read the same bit value.
Every IMM_PCDI/IMM_PCIX test in this Release uses numerically
different values for the two roles specifically so an incorrect
base-address offset produces an OBSERVABLY WRONG result.

## Why this Release marks Bit Manipulation's own complete closure

With this freeze, `BTST`/`BCHG`/`BCLR`/`BSET` support both bit-number
sources (register, R0243/R0253/R0254; immediate, R0244/R0255/R0256)
across every data-alterable destination (Dn, R0243/R0244; all seven
Memory `<ea>` submodes, R0253-R0256), and `BTST` alone additionally
supports its own PC-relative control addressing (this Release). No
further Bit Manipulation gap remains — this is recorded explicitly in
`CPU_MILESTONE_STATE.md`'s own history so the family's own completion
is not merely implicit in the absence of further work.

See `specs/bit_manipulation_pc_relative_semantics.md` for the full
instruction-semantics treatment.
