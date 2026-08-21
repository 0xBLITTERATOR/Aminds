# R0268 — Release-Specific Documentation

R0268 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: three more rows, using an opcode shape (fixed low byte,
register-field-free) already proven safe by CLR's/NOT's own AW/AL
forms and CMPI's own AW/AL forms.

## Why the near-identical Dn-only handlers were not simply copied

`ANDI/ORI/EORI #imm,CCR`'s own handlers share almost everything with
their Dn-only siblings from R0266: same top byte, same immediate-fetch
idiom, same bitwise operator per mnemonic. The fastest path to a
working-looking implementation would have been to copy one of the
Dn-only handler bodies and swap `cpu->d[reg]` for `cpu->sr`. That path
was not taken, because the ONE place the two forms genuinely diverge —
whether V and C get unconditionally cleared afterward — is exactly the
kind of detail a mechanical copy-paste is most likely to carry over by
accident. Writing the CCR handlers from the Motorola manual's own
description directly, rather than by editing a copy, meant that
detail had to be considered on its own terms rather than inherited
silently.

## Why each mnemonic got its own proof, not one shared assertion

It would have been enough, in principle, to write one comment
explaining "the CCR forms don't clear V/C the way the Dn-only forms
do" and trust that the same reasoning applies identically to all
three mnemonics. Three separate tests were written instead, each with
its own operand values chosen so the correct and incorrect formulas
diverge for that specific mnemonic's own bitwise operator. This is a
small amount of extra work for a genuine gain: a bug introduced later
in, say, the ANDI handler alone (unrelated to ORI or EORI) would still
be caught, rather than relying on a single shared claim that happens
to have been verified against only one of the three operators.

## Why "SR forms don't exist yet" is stated as a checked fact, not a guess

The exclusion of `ANDI/ORI/EORI #imm,SR` from this Release's own scope
rests on a specific, checkable claim: that this codebase has no
privilege-checking machinery anywhere. That claim was verified by
grep before the exclusion was written down, not inferred from the
general sense that the project is still early in its own exception-
architecture work. The distinction matters for whoever reads this
later — "we checked and found nothing" is a stronger, more falsifiable
statement than "we assume nothing exists yet," and it means the SR
forms' own future Release can start from a confirmed baseline rather
than needing to re-verify the same absence.

See `specs/immediate_ccr_semantics.md` for the full instruction-
semantics treatment.
