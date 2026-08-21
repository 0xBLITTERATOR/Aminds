# Technical Specification — Accuracy Classification
Release: R0257_CPU_Bit_Manipulation_Pc_Relative

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0256.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0257 reproduces `BTST`'s correct
documented *effect* for its own PC-relative Displacement and Indexed
addressing modes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the immediate form's own base-address offset genuinely re-derived, not assumed by analogy

The register form's own PC-relative base (`pc + 2`) is a direct,
unmodified reuse of LEA's/PEA's own R0241/R0242 finding and required
no new derivation. The immediate form is different: it has its own
leading bit-number extension word, a combination this codebase had
never previously needed to reconcile with the "PC-relative base = the
address of the extension word actually used" rule. Rather than assume
the immediate form's own base equals the register form's own (`pc +
2`), Musashi's own `m68ki_get_ea_pcdi`/`m68ki_get_ea_pcix` source was
read directly BEFORE any code was written, confirming the base tracks
whichever extension word the `<ea>` computation macro is invoked
against — which, for the immediate form, is the SECOND extension word
(`pc + 4`), because the bit-number word has already been consumed and
`REG_PC` advanced past it by the time the PC-relative macro runs. This
is the same "re-derive, don't assume" discipline applied throughout
this segment (e.g. R0249-R0252's own re-derivation of each
Shift/Rotate mnemonic's CCR shape rather than assuming symmetry with
its own quick-count sibling).

**Both derivations are proven by dedicated tests, not merely stated.**
The register-form test and the immediate-form test each use a
displacement/index value that only produces the correct result if the
base address is exactly right — for the immediate form specifically,
using DIFFERENT numeric values for the bit number and the
displacement (mirroring R0255's/R0256's own ordering-proof test
design) so that an implementation which incorrectly based the
PC-relative offset on the bit-number word's own address (a subtle,
plausible-looking bug) would produce an observably wrong result.

**Zero test-authoring bugs** — all 25 new checks passed on the first
build/test run, including the immediate form's own genuinely
unverified-before-this-Release base-address offset, the eighteenth
consecutive clean Release in this segment (R0240-R0257).

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

Nothing within Bit Manipulation. This Release closes the family's own
final gap.
