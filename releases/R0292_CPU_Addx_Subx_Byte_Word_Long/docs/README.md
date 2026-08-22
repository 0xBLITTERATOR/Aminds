# R0292 — Release-Specific Documentation

R0292 introduces **no new ADR**. Twelve more `k_opcode_table` rows,
reusing R0291's own extend-arithmetic mechanism (X-as-input, sticky
Z) combined with ADD's/SUB's own already-proven carry/borrow/overflow
formulas.

## Why ADDX+SUBX were bundled, unlike NEG+NEGX

R0290/R0291 deliberately split NEG and NEGX into separate Releases
because NEGX introduced a genuinely NEW mechanism (X consumed as a
computational input, the sticky-Z flag) that NEG itself never needed.
ADDX and SUBX are a different situation: both reuse that SAME
mechanism, already fully proven by R0291 — the only difference between
them is add vs. subtract, the identical relationship ADD and SUB
already have (and CLR/NOT, and AND/OR before them). Per the CPU
Release Optimization Protocol's own "batch aggressively when a pattern
is proven" clause, bundling them is the correct call: there is no
second new mechanism to isolate here, only a mechanical application of
an already-established one twice.

## The R/M bit-position derivation: the one place this Release could have gotten it wrong

Every other part of this Release was a mechanical combination of two
already-proven pieces (ADD's/SUB's own arithmetic, NEGX's own sticky-Z
helper). The one genuinely fresh derivation was where the R/M bit
(distinguishing `Dy,Dx` from `-(Ay),-(Ax)`) actually lives in the
opcode word. A plausible-looking first guess — bit 5, sitting right
next to the size field — turns out to be WRONG: it would have placed
ADDX's own predecrement form at the exact same bit pattern as the
real, already-implemented `ADD.B Dn,-(An)` memory-destination opcode
(`0xD120`). This was caught not by trial and error but by directly
consulting the real Motorola opcode tables and then CONFIRMING that
derivation against this codebase's own already-frozen `ADD_*_DN_PD`
constants before writing a single handler - the same "cross-check
against an already-frozen sibling" discipline this entire milestone
has applied consistently, here catching a plausible wrong turn before
it became a bug rather than after.

## Deliberately deviating from CMPM's own register-commit precedent

CMPM (R0287) commits each address register's own postincrement
immediately after that register's own read succeeds — a legitimate
choice, since CMPM never writes to memory and a partially-committed
register carries no risk of leaving stale-but-unwritten data behind.
ADDX/SUBX face a different risk profile: they DO write to memory, so
this Release deliberately chose the stricter "commit nothing until
everything (both reads AND the write) has succeeded" discipline every
single-operand memory-form handler in this codebase (NOT/CLR/NEG/
NEGX) already uses. Two dedicated tests
(`test_addx_l_pd_destination_read_failure_leaves_cpu_and_memory_completely_unchanged`
and its SUBX equivalent) specifically confirm that even a SUCCESSFUL
source read does not commit that register ahead of a subsequent
destination-read failure - the concrete behavioral difference this
choice produces relative to CMPM's own.

See `specs/addx_subx_semantics.md` for the full instruction-semantics
treatment.
