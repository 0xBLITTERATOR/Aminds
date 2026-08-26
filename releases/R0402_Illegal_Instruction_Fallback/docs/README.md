# R0402 — Documentation

## ADR-0021, and its Gate 2 review

`docs/adr/0021-illegal-instruction-fallback.md` — **Proposed, awaiting
Francesco's ratification.**

`gate2_architecture_review.md` here carries the review verbatim.
**PASS WITH CONDITIONS**, thirteen conditions, all applied before this
release froze — which is R0398's corrective rule working the first time
it was applied: *for a new-architecture ADR, the independent pass
precedes the freeze.*

It changed the design in five places, and found one blocking error of
fact in the ADR. Both are recorded in the release document rather than
smoothed over.

## ADRs annotated

- **ADR-0009** — its Decision says the Illegal Instruction row is
  reachable "not via the fallback path at all", and its Consequences
  say the legal-but-undecoded contract is "completely unchanged". Both
  now false.
- **ADR-0018** — Decision 1's "reach `NOT_IMPLEMENTED`"; Decision 5's
  registered §24.3 failure shape, which **got worse**. Decisions 8 and
  10 were load-bearing in the other direction: they are what forbade
  the counter ADR-0021's draft proposed.

## What ratification would commit to

- An opcode with no dispatch row raises vector 4, as hardware does.
- The distinction "unimplemented here" vs "illegal on a 68000" is
  **lost at the call site** and relocated to four instruments.
- `0x4AFC` keeps its row, and that row is **load-bearing**: it is the
  finite exception that lets a cross-check tell a row-less opcode from
  a decoded one.
- Four further items registered as debts rather than fixed (G-1…G-4).

If nothing is done, the code works and the ADR stays Proposed.
