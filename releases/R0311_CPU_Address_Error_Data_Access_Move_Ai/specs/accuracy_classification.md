# R0311 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is
  produced by R0310's own `am_cpu_raise_address_error`, reused
  verbatim — every field's own accuracy classification from R0310
  applies unchanged (all five fields correctly modeled except the
  disclosed IR placeholder).
- **The function code correctly distinguishes data space (5/1) from
  R0310's own program space (6/2)**, per the standard MC68000 3-bit
  function-code encoding — a genuinely new, correctly-modeled
  dimension this Release adds.
- **Scoped to exactly four handlers**: `handle_move_w_ai_dn`,
  `handle_move_l_ai_dn`, `handle_move_w_dn_ai`, `handle_move_l_dn_ai`.
  Every OTHER word/long data-access call site in the codebase (roughly
  1160 handlers) remains unchecked — a disclosed, tracked, in-progress
  rollout campaign, not a silent scope gap. `CPU_MILESTONE_STATE.md`
  and ADR-0011's own Consequences section name this explicitly.
- **The pushed `pc` is a disclosed deterministic choice**, not a
  faithful reproduction of real hardware's own less-deterministic
  mid-instruction value — see `specs/data_access_alignment_
  semantics.md` for the full reasoning. This is a genuine, stated
  divergence from cycle-exact hardware behavior, traded deliberately
  for debuggability.
- Byte-sized accesses correctly have no alignment constraint, matching
  real hardware — this Release does not (and should not) introduce
  any check for them.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
