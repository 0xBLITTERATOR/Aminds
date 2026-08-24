# R0368 — Documentation

- `research_btst_imm_scc_ea.md` — the Gate 0 record: findings F-1…F-6
  and hypothesis H-1, with the Authorized source's tables quoted
  verbatim.

## No new ADR

Reasoned fresh rather than inherited. No new mechanism, no new CPU
state, no boundary moved:

- Both forms are **existing mnemonics gaining addressing modes**
  through **ADR-0017's generic effective-address layer**, which exists
  for exactly this. `ea_read` already serves `#<data>`; `ea_write`
  already refuses non-alterable modes explicitly.
- Dispatch is **ADR-0018's index**, unchanged in mechanism — 113 more
  rows, and the exact counts its own test asserts were updated to
  match.

Gate Model Policy: Gate 0's dependency analysis found no genuinely new
architecture or CPU state, so no escalation trigger fired and Gates 2–5
stayed on the main session.
