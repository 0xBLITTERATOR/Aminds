# R0378 — Gate 0: §7's load-bearing claim, verified

The campaign brief §7 is explicit that its own central judgement rests on
a claim *"that has not yet been verified against the Authorized
source"*, makes verifying it R0378's Gate 0 obligation, and says: **if it
fails, the whole section is void and the campaign is re-planned.**

## The claim under test

> The MC68000 User's Manual, in its treatment of the group-0 exception
> frame, declares the stacked program counter **not reliably related** to
> the faulting instruction.

## Verdict: **CONFIRMED, and in stronger terms than the claim used.**

The manual does not say "not reliably related". It says **unpredictable**.

**MC68000 User's Manual, Section 6, exception processing sequence,
verbatim:**

> *"The current program counter value and the saved copy of the status
> register are stacked using the SSP. The stacked program counter value
> usually points to the next unexecuted instruction. **However, for bus
> error and address error, the value stacked for the program counter is
> unpredictable and may be incremented from the address of the
> instruction that caused the error.**"*

**And Section 5, on the bus error stack frame, verbatim:**

> *"the following information is placed on the supervisor stack:
> 1. Status register
> 2. Program counter (**two words, which may be up to five words past
> the instruction being executed**)
> 3. Error information"*

## What follows, and it is exactly what §7 predicted

- **The stacked PC is not a specification.** Matching MAME on it would
  be reproducing MAME's microcode rather than implementing the
  architecture — precisely what R0367's S-6 exists to prevent.
- **S-1 is a disclosed simplification, not a correctness gap.** The
  campaign's boundary stands, and §7 is not void.
- The same reasoning applies *a fortiori* to the eleven undefined SSW
  bits, where this model's zero is already its standing disclosed
  convention for an undefined field — R0370's treatment of V.
- The instruction register word carries whatever the prefetch pipeline
  holds and is not derivable without the pipeline.

**No release in this campaign may change these three fields.** That was
the brief's instruction and the manual now supports it.

## One observation the brief's own measurement invites

§7 records that the corpus's stacked PC, measured against the start of
the instruction, falls in a window of **−2 to +6**, with its most common
single value being **instruction start minus two**.

The manual says the value *"may be **incremented** from the address of
the instruction that caused the error"*. A value two bytes **before**
the instruction is not an increment of it.

So the corpus's most common stacked PC is not merely unspecified by the
manual — it is in the opposite direction from the only direction the
manual mentions. That strengthens rather than weakens §7's conclusion:
this field is microcode-specific, and chasing it would mean encoding
one implementation's pipeline state as though it were architecture.
