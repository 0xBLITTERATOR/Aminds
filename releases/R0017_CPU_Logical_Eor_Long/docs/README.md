# R0017 — Release-Specific Documentation

R0017 introduces **no new ADR** — the 12th consecutive Release
reaching this determination (after R0006 through R0016), each reasoned
fresh against Manifest §7.5's actual bar rather than assumed from
precedent. This is the most novel-*feeling* determination in that
streak, since EOR inverts a register-role convention every prior
two-operand handler followed - worth stating explicitly why it still
doesn't cross the architectural-boundary bar, not asserting "no new
ADR" by habit.

The dispatch mechanism (ADR-0007) is untouched: one more row,
mechanically the same "N+1th row" every Release since R0005 has added.
Reading the `Dn`/`<ea>` fields in a different role order than prior
handlers is a per-instruction data-flow detail internal to one handler
function (`handle_eor_l_dn_dn`) - it does not change ADR-0005
(CPU↔Memory direct call: EOR.L Dn,Dn touches no memory), ADR-0006
(execution stays a CPU-local primitive), or state ownership (Manifest
Sec 15.6: both the `Dn` source and the `<ea>` destination stay inside
`am_cpu_t`, exactly as every other Dn,Dn handler's operands do). The
role reversal is instruction semantics, documented precisely in
`specs/logical_eor_semantics.md`, not a boundary move.

## Correcting R0016's own framing, precisely

R0016's `docs/README.md` said "the eventual EOR Release" would need to
update `test_cpu_cmp.c`'s regression test at opcode `0xB100`. This
Release re-examined that claim rather than executing it blindly:
`0xB100` corresponds to opmode `100` (byte) - EOR.B's own future
territory, not EOR.L's (opmode `110`, this Release's actual scope).
Since R0017 implements EOR.L only, `test_cpu_cmp.c` is **not**
touched - confirmed via `git diff`, not assumed. The correction
R0016 anticipated remains real and necessary, but belongs to whichever
future Release implements EOR.B specifically. This distinction matters
precisely because getting it wrong either way (editing a file that
didn't need it, or skipping an edit that did) would be a real mistake
- not a difference worth glossing over.

See `specs/logical_eor_semantics.md` for the full instruction-
semantics treatment, including the register-role reversal derived
and proven (not just asserted), the CMPA.L/CMPM.L non-hazard facts,
and the same-register always-zero fact stated precisely against
SUB.L's own (different underlying reason, same surface behavior).
