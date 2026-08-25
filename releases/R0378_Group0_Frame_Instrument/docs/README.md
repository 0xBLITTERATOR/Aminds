# R0378 — Documentation

- `gate0_stacked_pc_ground_truth.md` — the campaign's load-bearing
  claim, verified against the Authorized source before any measurement
  was trusted. It is confirmed, in stronger terms than the claim used:
  the manual says the stacked PC is **unpredictable**.

## No new ADR

An instrument. No mechanism, no boundary, no CPU state, no dispatch
change. `git diff` on `src/` and `include/` is empty.

The campaign's out-of-scope boundary (§7 of the brief, S-2 of this
release's specification) is now grounded in the manual rather than in
recollection. That is a specification, not an architectural decision.
