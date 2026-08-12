# Technical Specification — MOVE.L (xxx).W,Dn Semantics
Release: R0045_CPU_Move_Absolute_Short

## Objective
Derive `MOVE.L (xxx).W,Dn`'s encoding as the project's SIXTH
addressing-mode mechanism — Absolute Short, MC68000 mode 111 with
register-field sub-selector 000 — establishing the mechanism first at
`.L` size, read direction, mirroring every prior mechanism's own
"establish first" pattern.

## Encoding

```
MOVE.L (xxx).W,Dn: 0010 DDD 000 111 000
```
followed by a single 16-bit extension word holding the signed absolute
address.

## A genuinely new MASK shape

Every prior addressing-mode row (mode 010 through 110) wildcarded its
own low 3 bits (the An/Xn register field) — the register selection was
always a variable. Absolute Short's own low 3 bits are NOT a register
field at all: they are a SUB-MODE SELECTOR distinguishing absolute
short (000) from absolute long (001), PC-relative displacement (010),
PC-relative indexed (011), and immediate (100) — all five of which
share the same mode-111 "extended" top 3 bits. This field is FIXED for
this specific instruction, not wildcarded.

`AM_CPU_OPCODE_MOVE_L_AW_DN_MASK = 0xF1FF` (not `0xF1F8` — the low 3
bits are fixed this time), `AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH = 0x2038`.

Verified TWO independent ways:

1. **Direct bit construction** from the field layout: size=10 (long),
   dest reg=wildcard (000 for the canonical zero-value), dest mode=000
   (Dn direct), source mode=111 (extended), source sub-mode field=000
   (absolute short) — `0010 0000 0011 1000 = 0x2038`.
2. **Decoding Musashi's own raw opcode-table row** `move 32 aw d`
   (`0010000111000...`, fetched directly). Per R0027's own column-
   order finding, this row names the WRITE direction (dest=aw=
   absolute-word, source=d=Dn direct) — decoding it (source register
   wildcarded, zeroed) gives `0x21C0`, and its own field positions
   (dest "register" field = 000 fixed, dest mode = 111 fixed, source
   mode = 000 fixed) directly confirm this Release's own read-
   direction field-position derivation is correct — only the roles of
   source/dest are swapped.

## No `read_address_register` call at all

Effective address = sign-extend(16-bit extension word) to 32 bits.
This is the project's FIRST addressing-mode handler with zero register
reads for its own address computation — no base register, no index
register, nothing. The extension word's own value, sign-extended, IS
the address.

## Sign-extension — a real MC68000 hardware fact, verified and tested
explicitly

Real Absolute Short addressing reaches the bottom AND top 32KB of the
24-bit physical address space via sign extension of the 16-bit
extension word: an extension word with its own top bit set (e.g.
`0x8000`) becomes a HIGH 32-bit address (`0xFFFF8000`), not a low one
(`0x00008000`). This is documented Motorola behavior, not a project
simplification, and is tested via the established directed-failure
idiom (R0041): since a genuinely high sign-extended address falls far
outside this project's own 1024-byte interim Memory, the test asserts
the resulting READ FAILS — if sign-extension were incorrectly
implemented as zero-extension, the read would incorrectly succeed
instead.

## PC advancement

`pc += 4` (opcode word + one 16-bit extension word) — the same one-
extension-word shape as Displacement's own `.L` form (R0037), reused
here with no register-addend term at all.

## A7 aliasing: not applicable, by construction

The first addressing mode where "no A7 exception" is true simply
because there is no register operand at all — not a "confirmed
absent" finding the way Displacement's and Indexed's own A7-exception
absence needed to be checked and proven.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 (CPU-Memory
interaction) is unaffected — the same `am_memory_read16`/`read32`
primitives. ADR-0007 (opcode dispatch table) is unaffected — one more
row, decoded exactly like every other row; ADR-0007 governs "one
handler per exact opcode pattern," not any specific MASK shape. The
absence of a register-based address term is instruction semantics
(this addressing mode simply has no register operand), not an
architectural boundary change.

## Two sequential fallible Memory reads

The extension-word read (at `pc+2`) and the effective-address read are
each independently fallible, reapplying R0037's own two-step-fallible-
read discipline unchanged.

## Non-collision with FIVE prior sibling rows — the project's first
five-sibling proof

Source-mode-111/register-000 is distinct from mode-010 (R0025),
mode-011 (R0029), mode-100 (R0033), mode-101 (R0037), and mode-110
(R0041) — all five already-real sibling rows, the largest non-
collision proof in this project's own history so far.

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025): N/Z data-dependent from
the fetched value, V/C unconditionally cleared, X unaffected.

## What remains deferred

`MOVE.L Dn,(xxx).W` (write direction); `MOVE.B/W (xxx).W,Dn`/
`Dn,(xxx).W` (byte/word waves); Absolute Long; PC-relative
displacement and indexed forms; immediate addressing; JMP, JSR;
odd-address checking.
