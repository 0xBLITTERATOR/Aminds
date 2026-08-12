# R0043 — Release-Specific Documentation

R0043 introduces **no new ADR** — the 38th consecutive Release
reaching this determination (after R0006 through R0042), reasoned
fresh against Manifest §7.5's actual bar.

## Why the byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`, both already existing.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

## Reuse across mechanisms, verified rather than assumed

R0039 found that Displacement addressing's own byte-sized read wave
needed no new machinery. This Release explicitly re-derived the same
question for Indexed addressing rather than treating that earlier
conclusion (about a DIFFERENT mechanism) as a template to copy: does
`am_memory_read8` need introducing? No — it already exists. Does an A7
exception apply at byte size for Indexed addressing? No — confirmed at
`.L` size that Indexed addressing has no such exception at any width,
on either register role. The underlying facts happen to match R0039's
own situation, but this Release checked them independently rather than
assuming a same-shaped precedent transfers automatically — the
distinction `CPU_MILESTONE_STATE.md`'s own prior "Next Atomic Action"
entry explicitly called for.

## Four pieces combined for the first time

Unlike any single prior Release, `handle_move_b_ix_dn`/`handle_move_w_
ix_dn` combine FOUR previously-separate, independently-proven pieces
in one handler body: extension-word sub-field decoding (R0041),
three-term address arithmetic (R0041), narrow-width Memory access
(R0027/R0004), and two-sided partial-width register writes (R0009).
No new mechanism was needed to compose them — confirmed by the fact
that all 104 new checks passed on the first build/test run, with no
interaction-effect bugs found during Gate 4.

See `specs/move_ix_dn_semantics_bw.md` for the full instruction-
semantics treatment.
