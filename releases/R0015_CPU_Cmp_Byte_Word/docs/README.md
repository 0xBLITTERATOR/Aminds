# R0015 — Release-Specific Documentation

R0015 introduces **no new ADR** — the 10th consecutive Release
reaching this determination (after R0006 through R0014), each reasoned
fresh against Manifest §7.5's actual bar rather than assumed from
precedent.

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th row" every Release since R0005 has added.
Combining four idioms (partial-width read-only, widen-for-flags-only
N/Z, real narrow-width V/C computation using SUB.B/W's own formulas,
and the never-stores/X-unaffected properties CMP.L established) in one
handler body is a data-flow/instruction-semantics detail
(`specs/cmp_semantics_bw.md`), not an architectural boundary change.
No existing boundary moves: ADR-0005/ADR-0006/state ownership (Sec
15.6) all unaffected, same reasoning as R0013/R0014.

ADR-0007 already settles "no shared/branching handlers" for
`handle_cmp_b_dn_dn`/`handle_cmp_w_dn_dn`/`handle_cmp_l_dn_dn`'s
independence - not a new decision this Release makes.

## A planned correction, third occurrence of this category

`tests/machine/test_cpu_cmp.c`'s two misdecode-regression tests for
opcodes `0xB000`/`0xB040` had their premise ("not yet implemented")
invalidated by this Release's own new opcodes - the same situation
R0013 hit for `test_cpu_add.c` and R0014 hit for `test_cpu_sub.c`.
Both tests are updated in place, following the established precedent.
The new assertion here is the sharpest version of the pattern: CMP.B/W
D0,D0 sets Z and modifies absolutely nothing - not even a computed
value the way ADD.B/W's self-doubling (R0013) or SUB.B/W's
always-zero (R0014) cases still involved a write.

## Completion milestone

With R0015 frozen, the three original arithmetic mnemonics named
across R0010-R0015 (ADD, SUB, CMP) are all complete at all three
Dn,Dn sizes (.B/.W/.L). This mirrors MOVE's own R0008→R0009
completion and closes out the "second wave" work this session's
planning repeatedly named as the natural next step.

See `specs/cmp_semantics_bw.md` for the full instruction-semantics
treatment, including both hand-verified boundary matrices (byte and
word, reused from `sub_semantics_bw.md`) and the re-verified
X-unaffected fact at narrow widths.
