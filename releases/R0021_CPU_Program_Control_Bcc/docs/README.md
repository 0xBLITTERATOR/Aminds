# R0021 — Release-Specific Documentation

R0021 introduces **no new ADR** — the 16th consecutive Release
reaching this determination (after R0006 through R0020), reasoned
fresh against Manifest §7.5's actual bar.

The dispatch mechanism (ADR-0007) is untouched: fourteen more rows,
each a fully-pinned top byte exactly like R0020's own `BRA` row. The
new shared helper, `resolve_conditional_branch`, is the same
"extract once N≥2 callers exist" idiom `set_nz_flags` already
established (R0005) - a non-branching computation helper, not a
dispatch mechanism change. Each of the fourteen handlers still
supplies only its own fixed condition test; which handler runs is
still decided purely by the table's own mask/match, never by a
handler reading the opcode's own condition field at runtime -
ADR-0007's "no shared/branching handlers" holds exactly as before.

## Why `handle_bra` is deliberately NOT refactored to share the new
helper

`resolve_conditional_branch`'s own logic could trivially subsume
`handle_bra`'s (BRA is "always `condition_true`"). This Release
chose NOT to make that change. Two reasons, both worth stating
explicitly rather than leaving the choice unexplained:

1. **R0020 is already frozen.** Retroactively modifying a prior
   Release's own handler - even a pure, behavior-preserving
   simplification - reopens a file the Manifest's own freeze process
   already closed. This project's practice throughout R0001-R0020 has
   been to touch a prior Release's own code only when a genuine defect
   or a real opcode collision demands it (e.g., R0018's correction to
   `test_cpu_cmp.c`, made only once EOR.B's real opcode collision was
   concrete) - never for a speculative cleanup with no such forcing
   function.
2. **A few duplicated lines are cheap; a shared dependency between
   two different mnemonics' own handlers is not free.** If a future
   Release ever needs to change BRA's own behavior in a way that
   should NOT also affect all fourteen Bcc conditions (or vice versa),
   a shared implementation would require carefully teasing the two
   apart again. Keeping `handle_bra` and `resolve_conditional_branch`
   textually independent - even though they overlap - avoids coupling
   two mnemonics' futures together for a savings of a handful of
   lines today. This is the same "duplication over premature
   abstraction" judgment this project's own engineering discipline
   already favors elsewhere (e.g., `handle_add_b_dn_dn` and
   `handle_sub_b_dn_dn` remain fully independent despite their own
   near-identical shape).

## The R0020-anticipated correction, made precisely

See `specs/bcc_semantics.md` for the full derivation of why `0x6200`
resolves to "branch taken, pc=base" and `0x6F00` resolves to "branch
not taken, pc=base+2" given a freshly-initialized `cpu`/`memory` pair
- both `test_cpu_bra.c`'s own corrected tests now assert exactly that,
matching what R0020's own comments predicted would need to happen
once this Release existed.
