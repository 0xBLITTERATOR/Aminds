# R0037 — Release-Specific Documentation

R0037 introduces **no new ADR**, reasoned fresh against Manifest
§7.5's actual bar rather than assumed either way - `CPU_MILESTONE_
STATE.md`'s own "Next Atomic Action" (written at R0036's freeze)
explicitly flagged this Release as "a strong candidate to break the
31-consecutive-release no-new-ADR streak" and required the question be
reasoned fresh, not defaulted. Having reasoned it through, the
determination is: no new ADR - the 32nd consecutive Release reaching
this conclusion, now including the first genuinely new addressing-mode
mechanism to be examined this carefully since predecrement (R0033).

## The two candidate architectural boundaries, examined explicitly

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected. This Release
   introduces no new Memory primitive - it calls `am_memory_read16`
   (already used by BRA/Bcc/DBcc for their own extension-word reads)
   and `am_memory_read32` (already used by every prior MOVE addressing-
   mode read), both unchanged. ADR-0005's boundary is about which
   SUBSYSTEM touches Memory (still only CPU), not which instruction or
   how many times a handler calls an existing primitive.

2. **The opcode dispatch table (ADR-0007).** Unaffected. One more
   MASK/MATCH row, one handler, decoded the same linear-scan way every
   prior row has been - `handle_move_l_di_dn` does not branch on the
   opcode's own fields to select a sub-handler; it is a single,
   non-branching handler exactly like every other table entry.

## Why the extension-word-as-address-input pattern is NOT new enough
to cross a boundary

The genuinely new fact this Release introduces - using a second,
already-proven-readable extension word as an ADDRESS-COMPUTATION
INPUT rather than a BRANCH-TARGET INPUT - is a new DATA-FLOW role for
an existing, already-proven mechanism (`am_memory_read16` at `pc+2`,
established by BRA/R0020, reused unchanged by Bcc/R0021 and DBcc/
R0024). It changes what the fetched value is USED FOR downstream, not
which subsystem reads it, how it's read, or the dispatch shape that
selects the handler. This is architecturally analogous to R0031's own
A7 byte-size exception (new INSTRUCTION SEMANTICS, not a new subsystem
relationship) and R0033's own decrement-before-access ordering (a new
ORDERING FACT within an already-proven read-then-commit shape) - both
of which also did not warrant a new ADR, for the identical reason: the
architectural BOUNDARIES (which subsystems talk to which, how dispatch
works) are unmoved; only instruction-level semantics are new.

## A concrete counter-consideration, addressed directly

One could argue: "this is the first instruction whose EFFECTIVE
ADDRESS is itself computed from two pieces of run-time state (a
register AND an extension word) rather than being either the register
alone or a small fixed constant offset from it" - and that this
represents a new EFFECTIVE-ADDRESS-COMPUTATION CONCEPT deserving its
own architectural record. This is a fair observation, but it describes
a new INSTRUCTION-SEMANTICS fact (how one particular addressing mode
computes its own address), not a new ARCHITECTURAL BOUNDARY in the
sense ADR-0005/ADR-0007 exist to record (which subsystems may call
which other subsystems, and how the dispatch table is structured).
Per Manifest Sec 7.5, an ADR records boundary/subsystem-relationship
decisions, not every new instruction-level algorithm - the correct
home for this fact is `specs/move_di_dn_semantics.md`, not a new ADR.

## First vs. mirror pattern, extended to a new dimension

R0025/R0029/R0033 (the FIRST instruction in each of the three prior
addressing-mode mechanisms) each introduced genuinely new machinery.
R0037, as the first instruction in a FOURTH mechanism (Displacement),
continues this pattern exactly as expected - it is not a "matrix-
completing" or "byte/word second wave" Release, so new machinery
(sign-extension, two-word pc advancement, two-step fallible-read
handling) was expected and delivered, consistent with every prior
"first" Release in this project's own addressing-mode history.

See `specs/move_di_dn_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation (verified two independent
ways) and the complete rationale for each new mechanism introduced.
