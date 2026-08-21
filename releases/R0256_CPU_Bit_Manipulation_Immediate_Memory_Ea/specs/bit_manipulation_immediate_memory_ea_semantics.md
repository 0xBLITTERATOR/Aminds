# Technical Specification — BTST/BCHG/BCLR/BSET #<data>,<ea> Semantics
Release: R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea

## Objective
Derive the encoding and CCR effects of `BTST`/`BCHG`/`BCLR`/
`BSET #<data>,<ea>` for the six remaining data-alterable Memory `<ea>`
submodes, precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding: mode field substitution, reusing R0254's own offsets applied to the immediate form's own base

Every submode reuses the SAME mode-field offsets R0254's own
register-form batch established (`PI = +0x0018`, `PD = +0x0020`,
`DI = +0x0028`, `IX = +0x0030`, `AW = +0x0038` with `MASK = 0xFFFF`,
`AL = +0x0039` with `MASK = 0xFFFF`), applied here to the immediate
form's own Dn-base MATCH values (`0x0800`/`0x0840`/`0x0880`/`0x08C0`)
instead of the register form's own (`0x0100`/`0x0140`/`0x0180`/
`0x01C0`). `MASK = 0xFFF8` for PI/PD/DI/IX (only the destination
register field is wildcarded - there is no bit-number-source register
field for the immediate form at all, unlike the register form).

## GENUINELY EXERCISES the two-extension-word ordering R0255's own AI submode could not prove

R0255's own AI submode has no addressing extension word of its own, so
its own tests could not distinguish "the bit-number word is correctly
read before any addressing word" from "the implementation would have
gotten the order backward if a second extension word existed." This
Release's own DI/IX/AW/AL submodes are the FIRST to have their own
addressing extension word(s), finally making the ordering
independently observable.

Re-confirmed directly from Musashi's own `btst,8,s`/`bchg,8,s`/
`bclr,8,s`/`bset,8,s` reference handlers: the bit-number extension
word (`OPER_I_8()`) is read UNCONDITIONALLY FIRST, before the `<ea>`
computation (`M68KMAKE_GET_OPER_AY_8`) begins - so for every submode
in this batch:

- The bit-number word occupies `pc + 2` (unchanged from R0255's own
  AI finding).
- The addressing-mode's own extension word(s) begin at `pc + 4`.
- `pc` advances by `4` for PI/PD (no addressing extension word,
  matching AI's own R0255 value exactly), `6` for DI/IX/AW (one
  addressing extension word), and `8` for AL (a 32-bit absolute
  address, four bytes).

Proven per submode with a dedicated test using DELIBERATELY DIFFERENT
numeric values for the bit number and the addressing computation - for
example, the DI test uses bit number `2` and displacement `16`: if an
implementation read the words in the WRONG order, it would either
compute the bit number as some transformation of `16` (wrong), or the
address as `An + 2` instead of `An + 16` (wrong), or both. Using
values that could not "accidentally" produce the correct result if
swapped is what makes this a genuine ordering proof, not merely a
smoke test.

## Every other fact re-confirmed unchanged from R0253's/R0254's/R0255's own establishment

Bit number modulo 8; Z set from the tested bit's own PRE-modification
value; N/V/C unaffected; each submode's own addressing computation and
read/write sequencing copied verbatim from the corresponding ADDQ.B
handler (R0230-R0240), now preceded by the bit-number extension-word
read rather than following nothing (BTST's own Dn form) or a register
read (the register-bit-number Memory forms, R0253/R0254).

## Failure paths: the bit-number extension-word failure, isolated per handler

Each submode's own handler reads the bit-number extension word FIRST;
if that read fails, `pc` is not advanced and no addressing computation
is even attempted. Proven with a dedicated test per submode per
mnemonic, placing the opcode word near `AM_MEMORY_INTERIM_SIZE`'s own
boundary (the project's own established `0x3FE` convention) so the
bit-number word read itself fails - with the relevant address register
(where applicable) holding a VALID value, isolating the extension-word
failure from any downstream destination-access failure (already
proven independently at R0255's own AI level, and structurally
identical here).

## MILESTONE: Bit Manipulation's own immediate-bit-number source is now complete

With this Release, `BTST`/`BCHG`/`BCLR`/`BSET #<data>,<ea>` support
every data-alterable destination mode (Dn plus all seven Memory `<ea>`
submodes) - mirroring the register-bit-number source's own equivalent
completion at R0254. The only remaining Bit Manipulation gap is BTST's
own PC-relative control addressing (`(d16,PC)`, `(d8,PC,Xn)`), which
applies to BTST alone since it never writes back to its destination.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all 24 of this Release's
own new opcode values before writing any code.

## What remains deferred

BTST's own PC-relative control addressing.
