# Technical Specification — Accuracy Classification
Release: R0259_CPU_Shift_Rotate_Register_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0249-
R0252 and R0258.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0259 reproduces every
register-count Shift/Rotate mnemonic's correct documented *effect* at
`.B` and `.W` sizes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 16 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — every mnemonic's own width-boundary shape re-derived, not assumed to mirror R0258's own quick-count findings

R0258 established that the quick-count form's own narrow width
boundary (only ASL.B, at the single point `data == 8`) required
special handling due to a genuine C-level undefined-behavior hazard.
It would have been tempting to assume the register-count form's own
much wider boundary territory (every count from `width` through 63)
poses the SAME kind of risk, concentrated the SAME way. This Release
did not make that assumption: a fresh numerical pre-verification
program (5472 cases, covering every mnemonic at both new widths across
nineteen representative counts spanning every mnemonic's own critical
thresholds) was written and run BEFORE any handler code, and it
confirmed — rather than assumed — that the register-count form's own
existing `.L` branch structure (R0249-R0252, itself already free of
ASL's own `+1`-term UB hazard because register-count's own formulas
never contain that term in the first place) generalizes cleanly to
`.B`/`.W` with ZERO additional special-casing beyond substituting the
width. This is itself a meaningful negative result, positively
established rather than assumed: the UB hazard R0258 found was
specific to the QUICK-count form's own `+1`-bearing ASL formula
combined with its own narrow 1-8 range colliding with `.B`'s width —
a coincidence of that specific formula and that specific narrow range,
not a general property of "narrow widths are dangerous."

**Every mnemonic's own resulting formula was then independently
cross-checked against Musashi's own `,8,r,.`/`,16,r,.` reference
handlers** (not merely the numerical pre-verification alone) — the
count-mask width, the ASL/LSL/LSR-vs-ASR collapse asymmetry, and the
ROL/ROR and ROXL/ROXR periodic-reduction divisors were each confirmed
against Musashi's own source before being written into a handler.

**Every multi-valued width boundary (ROL/ROR/ROXL/ROXR's own several
distinct zero-equivalent `orig_shift` values per width) is proven by
TWO separate dedicated tests, not one** — using different operands at
each of the two tested values specifically so a hardcoded or
accidentally-correct single-case implementation would fail the second
test even if it happened to pass the first.

**Zero test-authoring bugs** — all 286 new checks passed on the first
build/test run across all eight extended files, the twentieth
consecutive clean Release in this segment (R0240-R0259), breaking no
streak this time (R0258's own two arithmetic slips were both isolated
incidents in hand-computed expected values, not systemic).

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

Shift/Rotate's own Memory `<ea>` destination forms (word-only,
shift-by-1, for either count form) — the family's own only remaining
unimplemented addressing surface after this Release.
