# R0227 — Release-Specific Documentation

R0227 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: one more row. The CCR computation logic inside the handler
body reuses `handle_sub_l_dn_dn`'s own R0011 formula directly (inlined,
not called as a function) — instruction semantics (documented in
`specs/subq_semantics.md`), not a dispatch-mechanism or module-boundary
change. ADR-0005 (CPU↔Memory direct call) is unaffected — SUBQ.L
#<data>,Dn touches no memory. ADR-0006 (execution stays a CPU-local
primitive) is unaffected.

## Why this candidate was chosen over the ADDQ/SUBQ-to-An forms and the `<ea>` phase

R0226's own Gate 0 identified three viable next steps and left the
choice open rather than pre-committing. SUBQ.L was chosen because it
reuses the MOST already-proven infrastructure: the quick-data-field
extraction, MASK derivation, and Dn-direct dispatch shape are all
identical to ADDQ.L's own (R0225) — only the arithmetic operator and
CCR formula differ, both of which already exist in this project
(SUB.L Dn,Dn, R0011). The ADDQ/SUBQ-to-An forms would have required
writing this project's first-ever completely-flag-untouched code path
from scratch; the `<ea>` memory-destination phase would have been the
largest-scope candidate (potentially 14+ Releases). Neither was
inherently wrong to choose, but SUBQ.L offered the clearest,
lowest-risk next increment — consistent with the Manifest's own
"smallest viable increment" bias (Sec 4.6) when multiple valid paths
exist.

## Why the `test_cpu_addq.c` correction was not flagged in advance

Unlike R0226's own citation-trap warning (explicitly flagged at
R0225's Gate 0 for the byte/word CCR formula), the `OPCODE_SUBQ_L_SHAPE`
invalidation was NOT explicitly anticipated in R0226's own "Next
Atomic Action" notes. It was caught by the full `verify` target at
Gate 4 (a single `[FAIL]` in `test_cpu_addq`'s own suite), then
immediately recognized as the same established "opcode became real"
pattern already applied twice before in this project (`test_cpu_swap.c`
at R0007, `test_cpu_add.c` at R0013). This is worth noting explicitly:
Gate 0 anticipation is valuable when it happens, but Gate 4's own full
regression run remains the actual safety net when a cross-file
consequence isn't foreseen in advance — exactly the discipline the
Manifest's own Dual-Layer Validation Strategy exists to guarantee.

See `specs/subq_semantics.md` for the full instruction-semantics
treatment, including the operand-order re-verification and the
genuinely new "V and C can never both be set" symmetric finding.
