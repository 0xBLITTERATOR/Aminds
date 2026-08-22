# Technical Specification — Accuracy Classification
Release: R0286_CPU_Move_Sr_Destination

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0286 reproduces `MOVE SR,<ea>`'s
correct documented *effect* across all eight legal destination forms,
including the resolved discarded-read question.

## Sec 20.2 — closing an entire family, and answering the question its own Gate 0 left open

This Release completes the three-Release plan R0283's own Gate 0
proposed for the `MOVE to/from SR/CCR` forms, and with it, the entire
five-form `MOVE to/from SR/CCR/USP` family opened at R0283. It also
resolves the one open architectural question that family's own Gate 0
line explicitly flagged and declined to answer with confidence:
whether `MOVE SR,<ea>` shares CLR's own discarded-read-before-write
bus quirk. Dispatching dedicated research specifically for this
question, rather than either guessing or defaulting to "copy CLR's
own pattern defensively," reflects this project's own standing
practice (Manifest's own "Historical Accuracy Over Convenience"
priority) that accuracy means matching what real silicon actually
does, not maximizing worst-case caution by inventing an unsupported
quirk out of excess care.

## Why "clean write" is the better-justified answer, not merely the safer default

The research reasoned through WHY CLR's own quirk exists (shared
read-modify-write microcode with NEGX/NEG/NOT, all three of which
functionally need the read) and confirmed `MOVE SR,<ea>` does not
participate in that pathway despite occupying the same encoding-space
row — the row-sharing is confirmed to be an artifact of opcode-map
efficiency (the `SS=11` field value routing to an entirely different
instruction), not a shared execution pathway. This is a reasoned
conclusion from architectural first principles, not a coin flip
resolved by picking the more cautious-sounding option. Fabricating a
discarded read here to defensively mirror CLR would itself have been
the actual accuracy violation — inventing hardware behavior with no
supporting reasoning, in either direction.

## The encoding's own fourth-slot derivation, and why it strengthens confidence beyond R0284/R0285's own precedent

R0284 and R0285 each confirmed their own encoding by cross-checking
against one already-frozen sibling constant. This Release's own
encoding is confirmed by recognizing it as the FOURTH member of a
four-instruction family whose other three members (NEGX unimplemented,
CLR implemented and frozen since R0264, and the two already-frozen
`SS=11` repurposings from R0284/R0285) are all already independently
established in this codebase. This is a stronger form of cross-check
than either individual prior Release had available, since it draws on
three independent confirmed data points rather than one.

## Why the destination set is 8, not 12 — the risk of over-generalizing from the source forms

A naive pattern-match against R0284's/R0285's own twelve-form source
sets could have wrongly assumed the same twelve forms apply here.
This was avoided by correctly identifying `MOVE SR,<ea>` as a
WRITE operation (a destination, not a source) and applying the
already-established CLR destination-set precedent instead — the same
distinction R0264's own original Release already had to draw between
read-only and write-only `<ea>` legality.

## The `_dest_` naming disambiguation, stated explicitly

R0285's own `handle_move_sr_dn`/`_an`/`_ai`/etc. already exist for the
SOURCE direction. This Release's own handlers use a `_dest_` infix
specifically to avoid a silent naming collision that would have
compiled without error (a duplicate-name conflict would have been
caught by the compiler, but a near-miss naming choice that merely
LOOKED distinct while actually meaning something different would not
have been) — flagged explicitly in both the header doc comment and
here so a future reader understands this naming choice was deliberate.

## What remains deferred, stated honestly

- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates for `am_cpu_raise_exception` itself.
- **`RESET`/`STOP` as real instructions.** Both privileged, both
  ready to reuse R0281's own helper once implemented.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds eight internal decode extensions. Re-verified
via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
