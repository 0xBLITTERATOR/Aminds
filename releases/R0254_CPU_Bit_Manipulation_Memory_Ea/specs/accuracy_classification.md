# Technical Specification — Accuracy Classification
Release: R0254_CPU_Bit_Manipulation_Memory_Ea

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0253.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0254 reproduces `BTST`/`BCHG`/
`BCLR`/`BSET Dn,<ea>`'s correct documented *effect*, for all six
remaining data-alterable Memory `<ea>` submodes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 24 new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — lighter validation depth than R0253's own, justified by what is genuinely new

Unlike R0253 (the FIRST Memory `<ea>` destination form for this
family, which received full multi-angle validation - modulo-8
re-derivation, non-collision dispatch proofs, register isolation,
N/V/C poisoning, both Z directions), this Release's own 24 handlers
combine TWO already-fully-proven mechanisms (R0253's own bit-test-and-
modify-through-Memory logic; ADDQ.B's own R0230-R0240 addressing
computations) with no new CCR shape, no new bit-number formula, and no
new failure CLASS - only new failure INSTANCES of the same two classes
R0253 already established (destination read/write failure; extension-
word read failure). Per this project's own established practice (see,
e.g., R0240's own ADDQ/SUBQ `<ea>` batch, which also scoped its own
per-submode validation lighter than the FIRST `<ea>` submode's own
R0230 treatment), each submode therefore received a FOCUSED two-test
battery (basic addressing/bit-operation correctness; the submode's own
failure path) rather than R0253's own full battery repeated six times
per mnemonic - the modulo-8 formula, the Z-flag pre-modification-value
convention, N/V/C non-effect, and the dispatch mechanism's own
correctness are all already covered by R0253's own tests and do not
vary by addressing submode.

**What DID need submode-specific proof, and received it**: each
submode's own address computation (Displacement's own base+displacement
formula; Indexed's own base+index+disp8 formula with index
register/width decoding; Absolute Short's own sign-extension; Absolute
Long's own full 32-bit width) and each submode's own genuinely
different pc-advancement value and extension-word layout. Post-
Increment's and Pre-Decrement's own address-register commit-only-
after-success discipline was independently proven per mnemonic (not
assumed to transfer from BTST's own read-only case to BCHG's/BCLR's/
BSET's own read-modify-write case, since a write-failure path exists
for the latter three that BTST never exercises).

**Zero test-authoring bugs** - all 116 new checks passed on the first
build/test run across all four extended files, the fifteenth
consecutive clean Release in this segment (R0240-R0254).

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

PC-relative control addressing (for BTST only). The immediate-bit-
number form's own Memory `<ea>` destinations, any submode.
