# R0009 — Release-Specific Documentation

R0009 introduces **no new ADR** — the 4th consecutive Release reaching
this determination (after R0006, R0007, R0008), each reasoned fresh
against Manifest §7.5's actual bar rather than assumed from precedent.

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th row" every Release since R0005 has added.
What's new in R0009 is a handler body combining, for the first time in
one function, two idioms that already individually existed:
`handle_ext_w`'s masked-preserve store (R0007), now applied to a
*destination* register distinct from the source; and `handle_ext_w`'s
widen-for-flags-only trick, now applied to a value *read from* a
source register rather than computed in place. Combining two
pre-existing idioms inside one handler body is the same category as
MOVEQ's sign-extension of its immediate or EXT.W's flag-width
subtlety — resolved in `specs/move_semantics_bw.md`, not an ADR.

No existing architectural boundary moves: ADR-0005 (CPU↔Memory direct
call) is unaffected — MOVE.B/W Dn,Dn touches no memory beyond the
existing opcode fetch. ADR-0006 (execution stays a CPU-local
primitive) is unaffected. State ownership (Manifest Sec 15.6) is
unaffected — both the read and the write stay inside `am_cpu_t`.

Unlike R0007 (which reversed a real prior speculation on record — R0006
Section 15's guess that EXT would "likely warrant its own ADR"), there
was no prior speculation to reverse here either — R0008's Section 2
named the two-sided partial-width complication only as a reason for
*deferral*, never as a claim that it would need its own ADR. This
determination is, if anything, more clear-cut than R0007's and R0008's
— the same phrase R0008 used about itself relative to R0007 applies
again, one notch further.

See `specs/move_semantics_bw.md` for the full instruction-semantics
treatment, including the two distinct MOVEA/reserved-opcode adjacency
facts (`.B` vs `.W`) — real addressing-mode facts requiring careful,
separate documentation and dedicated tests, but not architectural
decisions either.
