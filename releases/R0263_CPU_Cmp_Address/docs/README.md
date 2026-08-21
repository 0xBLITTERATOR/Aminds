# R0263 — Release-Specific Documentation

R0263 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-four more rows, distinguished from CMP's own
existing rows purely by an opmode value that R0262 already proved is
collision-free for this exact family shape.

## Why CMPA's own prediction from R0262 still had to be independently verified, not just trusted

R0262's own spec named CMPA as the mnemonic that would break the
"shares MOVEA's/ADDA's/SUBA's addressing pattern, therefore shares
their CCR shape" assumption — it correctly predicted CMPA sets flags.
It would have been tempting to treat that prediction as settled and
move straight to implementation. This Release did not: the CCR
behavior, the exact flag formula, and (a question R0262's own
prediction never addressed at all) the BIT WIDTH at which the word
form's flags are computed were all independently re-derived against
Musashi before any code was written. The width question in particular
was a genuine unknown — R0262's own spec only established that ADDA/
SUBA sign-extend the source before an arithmetic operation, never
that any prior mnemonic combined a partial-width source with a
full-width flag computation. Musashi's own source settled it plainly
(every flag macro in `cmpa,16,.,.` is the `_32` variant), but that
answer was not something the R0262 prediction alone could have
supplied.

## Why the regression-test discovery ran wider than expected, and what that implies going forward

Gate 0 research predicted `test_cpu_cmp.c` would need twelve tests
updated — and it was exactly right. It did not predict
`test_cpu_eor.c`'s own twenty-two equivalent tests, because its own
research scope reasoned from CMP's and CMPM's own adjacency to CMPA,
not from EOR's own historical caution about the same collision. This
is not a Gate 0 failure so much as a reminder that "which files
reference this specific opcode-shape constant" is a question best
answered by a direct, exhaustive `grep` across the ENTIRE test tree
before declaring a regression fix complete — which is what eventually
surfaced `test_cpu_eor.c`, but only after a first `verify` run had
already reported "fixed" prematurely on the basis of `test_cpu_cmp.c`
alone (itself only fully surfaced because of the same chained-command
early-exit behavior R0262 already documented). Future Releases
introducing a new opmode/mode value that lives in a densely-populated
top-nibble family (as CMP's `0xB` and EOR's `0x[8BC]` both are) should
run that exhaustive grep BEFORE the first `verify` attempt, not after
a partial failure suggests it.

## Why the same-register ordering test still exists even though the code was generated, not hand-written

This Release's own handlers were mechanically generated from R0262's
own ADDA handlers, and the postincrement-before-destination-read
ordering therefore carries over by construction — there was no new
ordering DECISION to make. A dedicated test was still written anyway
(`test_cmpa_w_pi_same_register_ordering`), because "the code was
generated from an already-correct source" is a claim about the
generation PROCESS, not a substitute for evidence about the generated
CODE's own actual behavior. The test uses operand values engineered so
a wrong ordering would produce a visibly different C-flag outcome,
giving that evidence directly rather than relying on the construction
argument alone.

See `specs/cmpa_semantics.md` for the full instruction-semantics
treatment.
