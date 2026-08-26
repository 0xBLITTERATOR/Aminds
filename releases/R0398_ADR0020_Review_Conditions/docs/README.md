# R0398 — Documentation

## The independent review, verbatim

`adr0020_independent_review.md`. Filed here rather than in R0394's
`docs/` because R0394 is frozen and §11.2 forbids editing a frozen
release, including by addition.

Run **blind**: the reviewer opened R0394's self-review only after
freezing its own verdict and thirteen findings, then appended a
reconciliation appendix. That appendix is the most useful part of it —
it confirms the self-review's contract-preservation and Decision 2
findings by independent method, and shows that two of its checks were
*correct but one step short*: R-2 grepped for the enumerators rather
than the deleted macro's own name, and R-3 read the ordering correctly
without noticing nothing tested it.

## ADRs amended

- **ADR-0020** — Decision 2 sharpened, Decision 5 gained the lifetime
  clause, a §15.2/§15.3 section added, Alternative (D)'s second reason
  withdrawn, Alternative (E) added, "Review status" rewritten, and
  "Amends: nothing" corrected to name ADR-0013.
- **ADR-0013 Decision 4** — the discharge recorded in the amended
  document, per this project's own convention.

## ADR-0020's ratification is still open

The review's closing answer is explicit: ratifying it as R0394 left it
was the option not to take, because the rule was stated and quietly
broken. With condition 1 applied as a sharpening rather than a widening,
it says yes.
