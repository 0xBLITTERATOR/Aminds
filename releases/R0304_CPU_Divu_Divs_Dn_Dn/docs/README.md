# R0304 — Release-Specific Documentation

R0304 introduces **no new ADR**. Two more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) and
`am_cpu_raise_exception` (ADR-0009) verbatim for the divide-by-zero
trap.

## First release under the Concurrent Release Execution protocol - found not viable

Francesco added `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` just
before this Release opened, extending the CPU Architecture Release
Optimization Protocol with rules for running multiple releases
concurrently. At Gate 0, every standing candidate in the milestone's
own backlog (DIVU/DIVS, MOVEM, MOVEP, Address Error) was checked
against the new protocol's own dependency-gate rule 3 ("new
mechanisms stay singleton releases"). All four introduce genuinely
new architecture, so none could be paired into a concurrent batch -
R0304 proceeds sequentially, exactly as every prior Release has. This
is stated explicitly here rather than silently reverting to the old
cadence without comment, so a future reader can see the new protocol
was actually applied (and correctly found inapplicable), not
overlooked.

## Two independent failure paths for one operation - a genuine first

Every prior trap-capable instruction (CHK, TRAPV) has exactly one
trigger condition. DIVU/DIVS are architecturally different: divide-
by-zero traps (cannot proceed), quotient overflow aborts without
trapping (a defined, non-exceptional outcome). Conflating these two
into a single "failure" concept would have been a correctness bug -
the CCR/register effects differ completely (a trap replaces `sr`/`pc`
via the exception frame and leaves `Dx` untouched only because the
handler never reaches the write; overflow explicitly aborts the
write while continuing normal execution).

## A wrong recollection caught before it became a permanent claim

An initial draft of this Release's own canary-opcode migration
proposed `MOVEM.W <ea>,#reglist`'s own base opcode from memory
(`0x4880`). Cross-checking this against the current `k_opcode_table`
before writing it into any header comment revealed it was already
`EXT.W`'s own real, long-frozen opcode (R0007) - the recollection was
simply wrong. Rather than attempt a second guess at MOVEM's exact bit
layout without a reference to verify against, the canary was chosen
instead from DIVU's own next addressing-mode extension
(`DIVU.W (A0),D0`, `0x80D0`), whose derivation is mechanical (the
same `MASK/(mode << 3)` formula already proven twice) rather than
recalled. This is recorded here as the concrete lesson: a claim about
a specific real-hardware opcode value belongs in a permanent doc
comment only after direct verification against either the current
codebase's own dispatch table or an authoritative reference - never
from memory alone, however confident it feels in the moment.

See `specs/divu_divs_semantics.md` for the full instruction-semantics
treatment, including the two-failure-path breakdown and the
INT32_MIN/-1 undefined-behavior guard.
