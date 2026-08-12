# Technical Specification — MOVE.L (d8,An,Xn),Dn Semantics
Release: R0041_CPU_Move_Indexed

## Objective
Derive `MOVE.L (d8,An,Xn),Dn`'s encoding and its own brief-format
extension word decode as the project's FIFTH addressing-mode
mechanism — Address Register Indirect with Index (8-Bit
Displacement), MC68000 mode 110 — establishing the mechanism first at
`.L` size, read direction (mirroring R0025/R0029/R0033/R0037's own
"establish the mechanism first" pattern for every prior mechanism).

## Encoding (first opcode word)

```
MOVE.L (d8,An,Xn),Dn: 0010 DDD 000 110 AAA
```
followed by a second 16-bit "brief format" extension word whose own
bits must be decoded (see below) — the dispatch table's own MASK/MATCH
only govern this first word.

Derived by substituting source mode `110` for R0037's own already-
verified source mode `101` (`0x2028`) — the same "increment source
mode by (new-old)*8" algebra R0029/R0033/R0037 each already used:
`0x2028 + (0b110-0b101)*8 = 0x2030`.

`AM_CPU_OPCODE_MOVE_L_IX_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_IX_DN_MATCH = 0x2030`.

## Ground-truth note — verified TWO independent ways

1. **Algebraic substitution** (above).
2. **Direct decoding of Musashi's own raw opcode-table row**
   `move 32 ix d` (`0010...110000...`, fetched directly). Per R0027's
   own column-order finding (col1=DESTINATION, col2=SOURCE), this row
   names the WRITE direction (`MOVE.L Dn,(d8,An,Xn)`, a future
   Release's own territory) — decoding it (with wildcards zeroed)
   gives `0x2180`, independently confirming the dest-mode-step
   arithmetic R0038 already established (`0x2140 + 0x40 = 0x2180`).
   This Release's own READ direction has no specifically-named row —
   it lives inside the general `move 32 d .` catch-all
   (`0010...000......`, legend `A+-DXWLdxI`), whose lowercase `x`
   letter — immediately following the `d` letter Displacement
   addressing already confirmed (R0025-R0037) — confirms Indexed
   addressing as a legal source at this size.

## The brief extension word — genuinely new machinery

Every prior addressing-mode Release's own extension word (R0037-R0040)
is read as ONE atomic 16-bit signed value. This Release's own
extension word requires decoding multiple SUB-FIELDS, verified against
TWO independent sources before implementing:

1. Web search summarizing the Motorola PRM's own prose description.
2. Musashi's own `m68ki_get_ea_ix` function (`m68kcpu.h`), specifically
   the `CPU_TYPE_IS_010_LESS` branch — the one that applies to a real
   MC68000 (this project's own A500 target), NOT the 68020+
   full-extension-format branches this project deliberately does not
   implement:

```c
Xn = REG_DA[extension>>12];     /* Xn: bit15 (D/A) + bits14-12 (reg#) */
if(!BIT_B(extension))           /* bit 11: W/L size */
    Xn = MAKE_INT_16(Xn);       /* sign-extend low 16 bits if W-sized */
return An + Xn + MAKE_INT_8(extension);  /* + signed 8-bit displacement */
```

Bit layout implemented:

```
bit 15:     index register type (0 = Dn, 1 = An)
bits 14-12: index register number (0-7)
bit 11:     index size (0 = sign-extend low 16 bits to 32;
                        1 = use the full 32-bit register value)
bits 10-8:  unused/reserved on real MC68000 (a SCALE field on
            68020+ only — explicitly out of scope; Musashi's own
            010-or-less branch does not even inspect these bits)
bits 7-0:   signed 8-bit displacement
```

Effective address = `An + Xn(sign-extended per its own size bit) +
sign-extend(d8)` — a THREE-term sum, computed via the same
`int64_t`-widen-then-truncate idiom `handle_bra` (R0020) and
`handle_move_l_di_dn` (R0037) already established for two-term sums,
extended here to three terms.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 (CPU-Memory
interaction) is unaffected — the same `am_memory_read16`/`read32`
primitives. ADR-0007 (opcode dispatch table) is unaffected — one more
row, one non-branching-on-DISPATCH handler. The handler's own internal
`index_is_an`/`index_is_long` conditionals are ordinary instruction
DATA FLOW, not opcode SELECTION — the same category of internal
branching `resolve_conditional_branch`/`resolve_dbcc` already exercise
without violating ADR-0007, which governs how handlers are SELECTED,
not what a selected handler's own body computes. The 36th consecutive
Release reaching a "no new ADR" determination.

## A7 aliasing on BOTH register roles

The base register (An) is read via `read_address_register`, exactly as
every prior mechanism's own base register — A7 resolves to usp/ssp.
**New this Release**: the INDEX register can ALSO be A7 (Xn is not
restricted to A0-A6). `read_address_register` is reused UNCHANGED for
this role too — proven register-number-agnostic by construction, not
coincidence — verified with dedicated tests distinct from the
base-register A7 tests. Real MC68000 hardware has no special stack-
alignment concern for an address register used as a plain INDEX value
(unlike auto-modifying postincrement/predecrement's own write-back),
confirmed by the absence of any such handling in Musashi's own decode
logic above.

## Sign-extension: two genuinely distinct widths in one instruction

The index register's own W-sized sign-extension (16-bit → 32-bit,
reapplying the same mechanism R0037 already proved) and the
displacement's own 8-bit sign-extension (`int8_t` → `int32_t`, the
FIRST 8-bit — not 16-bit — signed addressing arithmetic in this
project) are both exercised, with dedicated contrast tests for each:
the index-size contrast uses the SAME register value with only the
size bit flipped (W succeeds in-bounds, L deliberately lands out of
Memory's own 1024-byte range and fails — a directed-failure contrast,
since a genuinely large full-32-bit offset cannot land in-bounds
within this project's own deliberately small interim Memory, the same
test-design constraint R0037 already navigated for its own large-
displacement test).

## Two sequential fallible Memory reads

The extension-word read (at `pc+2`) and the effective-address read are
each independently fallible, reapplying R0037's own two-step-fallible-
read discipline unchanged.

## Non-collision with FOUR prior sibling rows — the project's first
four-sibling proof

Source-mode-`110` is distinct from mode-`010` (R0025), mode-`011`
(R0029), mode-`100` (R0033), and mode-`101` (R0037) — all four
already-real sibling rows, plus mode-`001` (still-excluded An direct).
Five dedicated regression tests (one not-yet-implemented shape plus
four already-real siblings) confirm all four continue to decode
correctly.

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025) and `MOVE.L (d16,An),Dn`
(R0037): N/Z data-dependent from the fetched value, V/C unconditionally
cleared, X unaffected.

## What remains deferred

`MOVE.L Dn,(d8,An,Xn)` (the write direction); `MOVE.B/W (d8,An,Xn),Dn`
and `MOVE.B/W Dn,(d8,An,Xn)` (the byte/word waves, both directions);
absolute short/long addressing; PC-relative addressing (which reuses
this Release's own index-decoding machinery with `pc` instead of `An`
as the base — `(d8,PC,Xn)` — a natural future combination); immediate
addressing; JMP, JSR; odd-address checking.
