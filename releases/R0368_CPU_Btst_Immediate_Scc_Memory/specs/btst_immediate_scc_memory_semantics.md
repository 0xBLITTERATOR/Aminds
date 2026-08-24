# Specification — BTST Dn,#<data> and Scc <ea>

## S-1 — BTST Dn,#<data>

**Encoding.** `0000 rrr 100 111 100` — mask `0xF1FF`, match `0x013C`.
`rrr` is the data register holding the bit number.

**Legality.** The immediate destination is available to **BTST alone**
among the bit instructions. BTST does not write its destination, so
`#<data>` is a legal *data* addressing mode for it while remaining
illegal for BCHG/BCLR/BSET, which are alterable. Corroborating
evidence: the reference corpus contains cases for the dynamic form and
**none** for `BTST #n,#<data>`.

**Operand.** One extension word; the operand is its **low byte**
(R0057's established rule: the extension word is fetched whole).

**Bit number.** The operand is a **byte**, so the bit number is taken
**modulo 8** — the rule every memory-destination BTST form follows.
`handle_btst_dn_dn`'s modulo 32 belongs to the register destination
alone (Table 8-8's Long row) and must not be applied here. A modulo-32
implementation passes every case with a bit number below 8 and fails
only above it, so `test_btst_dn_imm_takes_the_bit_number_modulo_eight`
tests bit number 24 specifically.

**Flags.** Z alone is written, from the tested bit's complement. X, N,
V and C are untouched.

**pc.** Advances by 4.

**Timing.** `8 (2/0)` — Table 8-8 BTST Dynamic/Memory (Byte) `4 (1/0)+`
plus Table 8-1 `EA(#<data>, Byte) 4 (1/0)`. See S-4.

## S-2 — Scc <ea>

**Encoding.** `0101 cccc 11 mmmrrr`. This release adds the seven
**data alterable** memory modes: `(An)`, `(An)+`, `-(An)`, `(d16,An)`,
`(d8,An,Xn)`, `(xxx).W`, `(xxx).L`. `Dn` already existed (R0023).
Not `An` direct, not PC-relative, not immediate.

**Value.** `$FF` when the condition holds, `$00` when it does not.

**The memory form writes on BOTH outcomes.** This is the property that
distinguishes it from the register form and it is normative: a false
condition writes `$00`, it does not leave the destination alone.

**Flags.** None. Scc writes no condition code at any destination.

**Timing.** `8 (1/1)+` for **both** outcomes (Table 8-6), plus Table
8-1's effective-address time:

| EA | cell |
|---|---|
| `(An)`, `(An)+` | 12 (2/1) |
| `-(An)` | 14 (2/1) |
| `(d16,An)`, `(xxx).W` | 16 (3/1) |
| `(d8,An,Xn)` | 18 (3/1) |
| `(xxx).L` | 20 (4/1) |

There is **no true/false split** in any of them.

## S-3 — Mask disjointness is normative, not incidental

`DBcc` occupies mode `001` of Scc's own encoding space. **No Scc row
may cover mode 001.** Any future widening of an Scc mask must preserve
this, and must not delegate the protection to ADR-0018's
first-writer-wins ordering, which would make correctness depend on
table position. `test_scc_memory_rows_do_not_swallow_dbcc` is the
standing check.

## S-4 — H-1: a deliberate divergence from the reference corpus

The manual gives `BTST Dn,#<data>` = **8 (2/0)**. The R0367 corpus
reports **10**, over all 58 of its cases.

The manual admits no composition producing 10: its Dynamic/Register row
(6) carries no `+`, so no effective-address time may be added to it.
The corpus is not an Authorized Technical Ground Truth source and does
not outrank the manual (§11.1, and R0367's S-6).

**8 stands.** The divergence is expected, declared, and asserted in the
timing test with its reasoning inline.

**Falsifying trigger:** a bus-level hardware trace, or a Motorola cell
that explicitly addresses an immediate destination for dynamic BTST,
showing 10. Until then this cell is not to be "fixed" toward the
corpus.
