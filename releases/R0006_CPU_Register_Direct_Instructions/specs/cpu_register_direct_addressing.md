# Technical Specification — CPU Register-Direct Addressing
Release: R0006_CPU_Register_Direct_Instructions

## Objective
Explain the one new architectural concept this Release introduces,
and why CLR.L/NOT.L/SWAP together count as a single concept rather
than three unrelated ones.

## The new concept: register as operand, not just destination

MOVEQ (R0005) writes a value to a data register, but never reads that
register's existing content — the immediate comes entirely from the
opcode. CLR.L, NOT.L and SWAP are the first instructions in this
project where the destination register's *existing* value is also the
*source* of the operation:

- NOT.L reads `Dn`, bitwise-complements it, writes the result back.
- SWAP reads `Dn`, exchanges its two 16-bit halves, writes the result
  back.
- CLR.L is the degenerate case: it reads nothing meaningful (the
  result is always 0 regardless of the prior value), but it shares the
  same *addressing* shape — Dn is both the addressing-mode target and
  where the (fixed) result lands.

This is why the three belong in one Release: they share not just
MOVEQ's CCR shape (V/C cleared, X unaffected) but a genuinely new
addressing relationship — Dn-direct as a read-modify-write target —
that MOVEQ never exercised. EXT was evaluated against this same test
and excluded (see the parent Release Document, Section 2): it shares
the addressing relationship but adds two further, independent
complications (two opcodes; a CCR computation on a value distinct from
what's stored) that would make this Release do more than one new
thing.

## Decode shape

All three opcodes fix every bit except the 3-bit register field (bits
2-0) — the tightest possible wildcard, narrower than MOVEQ's combined
register+immediate field, because Dn-direct is architecturally the
only addressing mode in scope (for CLR/NOT, real MC68000 hardware
supports other destinations too; this Release restricts to Dn — see
`register_only_l_only_scope.md`). No new dispatch mechanism is
introduced: three more rows in the existing `k_opcode_table`
(ADR-0007), each with its own dedicated static handler, exactly as
ADR-0007's "Future Implications" anticipated.

## No new ADR

This Release does not revisit any previously-deferred architectural
question the way R0005's dispatch-table introduction did against
R0004. See `docs/README.md` for the explicit confirmation.
