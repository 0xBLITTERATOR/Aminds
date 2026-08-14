# Docs — R0103

## No new ADR

Reasoned fresh: this Release changes the `const`-ness of one existing
function parameter across `am_cpu_execute_instruction` and every
opcode handler. It does not touch:

- ADR-0005 (CPU-Memory Interaction) — the CPU still calls Memory's own
  public accessor functions directly; no Machine Bus is introduced,
  and the direct-call pattern this ADR established is unaffected.
- ADR-0007 (Opcode Dispatch Table) — the dispatch mechanism, table
  shape, and linear-scan strategy are all unchanged; only the
  parameter type inside the already-existing handler signature
  changes.

No genuinely new architectural pattern or subsystem relationship is
introduced. This is a mechanical API correctness fix.

## Origin: the 2026-08-14 architecture review

Between R0099 and R0100, Francesco requested an independent
architectural review of five proposed CPU-core revisions and a
proposed roadmap PAUSE (see `aminds_dev_process.md` for the full
review and its reasoning). The review rejected the PAUSE but approved
two items for opportunistic, non-blocking scheduling:

1. This Release (`const am_memory_t *` API cleanup).
2. `CLR.B`/`CLR.W`/`NOT.B`/`NOT.W` (its own separate Release, R0104).

Both were explicitly reasoned to be low-risk, low-scope items that
neither require nor benefit from being bundled with the ongoing SUB
`<ea>` addressing-mode sequence, consistent with Manifest §5.3
(Release Scope Discipline) and Roadmap §10 ("every Release introduces
exactly one new architectural concept"). Francesco confirmed the
review's recommendation and delegated the exact scheduling moment to
Claude's own judgment; R0102's own freeze (SUB's Displacement
mechanism reaching full completion) was identified as the natural
pause point, immediately before Indexed (SUB's own fifth mechanism)
begins.
