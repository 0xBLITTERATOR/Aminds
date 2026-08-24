# R0372 — Documentation

## No new ADR

A test-authoring defect. No architecture, no mechanism, no CPU state,
and no machine behaviour changed.

## Provenance

Found by R0371's Gate 2 architecture review, which was itself run
because Francesco requires an independent structured review of every
new-architecture ADR. The review's own verdict is archived at
`releases/R0371_CPU_Predecrement_Commits_Before_Access/docs/gate2_review.md`.

Worth recording plainly: this defect was not found by the CPU's own
test suite, by the reference vectors, or by MCL68. It was found by
someone reading the tests. That is a third kind of instrument, and this
release is the evidence that it earns its place alongside the other two.
