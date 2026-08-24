# R0367 — Documentation

- `research_reference_vectors.md` — the Gate 0 record: findings
  F-V1…F-V6 and hypothesis H-V1, including the two blocking findings
  (the pc offset and the address map) and how each was resolved.

## No new ADR

Reasoned fresh rather than inherited. This release introduces no
architectural decision: it adds no mechanism to the machine, changes no
boundary, and creates no new CPU state. `src/` and `include/` are
untouched.

The `--wrap` interposition lever it uses is not new either — R0355
established it for the memfault harness, and this release's own
`specs/harness_boundary.md` records the one new constraint that follows
from having two users of it (they never share a binary).

What this release *does* create is a normative method
(`specs/vector_track_method.md`), which is where a future change to the
comparison rules must be argued.
