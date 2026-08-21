# Technical Specification — BTST/BCHG/BCLR/BSET Dn,<ea> Semantics
Release: R0254_CPU_Bit_Manipulation_Memory_Ea

## Objective
Derive the encoding and CCR effects of `BTST`/`BCHG`/`BCLR`/
`BSET Dn,<ea>` for the six remaining data-alterable Memory `<ea>`
submodes, precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding: mode field substitution, verbatim from ADDQ.B's own submode values

Every submode reuses the exact same `0000 sss 1 tt mmm rrr` table
shape R0243's/R0253's own forms established, varying only the mode
field (bits 5-3) and, for Absolute Short/Long, the register field
(bits 2-0):

| Submode | Mode (`mmm`) | `rrr` | MASK | MATCH offset from Dn base |
|---|---|---|---|---|
| Post-Increment (PI) | `011` | wildcarded (An) | `0xF1F8` | `+0x0018` |
| Pre-Decrement (PD) | `100` | wildcarded (An) | `0xF1F8` | `+0x0020` |
| Displacement (DI) | `101` | wildcarded (An) | `0xF1F8` | `+0x0028` |
| Indexed (IX) | `110` | wildcarded (An) | `0xF1F8` | `+0x0030` |
| Absolute Short (AW) | `111` | `000` (fixed) | `0xF1FF` | `+0x0038` |
| Absolute Long (AL) | `111` | `001` (fixed) | `0xF1FF` | `+0x0039` |

These mode-field values and MASK shapes are IDENTICAL to ADDQ.B's/
SUBQ.B's own R0230-R0240 submodes - the mode field lives at the same
bit position (5-3) in both instruction families, so no new derivation
was needed beyond confirming the position matches (it does, since both
families share the general `<ea>` field layout the MC68000's own
instruction set uses throughout).

`MATCH` for each submode/mnemonic pair is that mnemonic's own Dn-form
MATCH (R0243's own `0x0100`/`0x0140`/`0x0180`/`0x01C0`) with the
offset above ORed in - e.g. `AM_CPU_OPCODE_BTST_PI_MATCH = 0x0100 |
0x0018 = 0x0118`. Cross-checked against a well-known real-hardware
opcode value: `BTST D1,(A0)+ = (0x0118 | (1 << 9)) = 0x0318`.

## Addressing computation and read/write sequencing: copied verbatim from ADDQ.B's own R0230-R0240 handlers

Each submode's own address computation is IDENTICAL to the
corresponding ADDQ.B handler's own, substituting the bit-test-and-
modify computation for the arithmetic one:

- **PI**: `address = read_address_register(cpu, reg_an)`; the address
  register is updated by `postincrement_byte_amount` ONLY after the
  destination read (and, for BCHG/BCLR/BSET, the write) succeeds.
- **PD**: `new_address = read_address_register(cpu, reg_an) -
  predecrement_byte_amount(reg_an)`; the address register is updated
  to `new_address` only after the read (and write) succeeds.
- **DI**: a 16-bit signed displacement extension word is read at
  `pc + 2`; `address = base + displacement` (base = the address
  register's own current value).
- **IX**: a 16-bit "brief" extension word is read at `pc + 2`, encoding
  the index register (Dn or An), its own width (word/long,
  sign-extended if word), and an 8-bit signed displacement;
  `address = base + index_value + disp8`.
- **AW**: a 16-bit extension word at `pc + 2`, sign-extended to 32
  bits, is the absolute address directly.
- **AL**: a 32-bit extension "word" (four bytes) at `pc + 2` is the
  absolute address directly.

## Bit number remains modulo 8

R0253's own finding is unchanged across every submode - the
destination is always a single byte in memory, regardless of which
addressing mode located it.

## Z, N/V/C: unchanged from R0253's own establishment

Z is set from the tested bit's own PRE-modification value (reusing
`set_z_flag_from_tested_bit` unchanged); N/V/C are unaffected. Neither
fact required re-derivation for any of the six submodes, since neither
depends on how the destination byte's own address was computed.

## Failure paths: two genuinely distinct shapes, both already proven by ADDQ.B's own precedent

- **PI/PD**: the destination byte READ can fail; if it does, the
  address register is left completely uncommitted (neither
  incremented nor decremented). For PD specifically, the decrement
  arithmetic itself can produce an address that is out of bounds
  (e.g. decrementing from address `0` wraps to `0xFFFFFFFF`), which is
  itself just another way the subsequent read fails - no separate
  "decrement failed" status exists, since the decrement is plain
  unsigned arithmetic that cannot fail on its own.
- **DI/IX/AW/AL**: the extension word (or, for AL, the 32-bit address
  word) is read FIRST, before the destination byte; if that read
  fails, `pc` is not advanced and the cpu is left completely
  unchanged. If the extension word read succeeds but the SUBSEQUENT
  destination byte read (or, for BCHG/BCLR/BSET, the write) fails, the
  cpu is likewise left completely unchanged - matching the "commit
  only after every fallible step succeeds" discipline this project's
  own Memory-accessing handlers have followed since R0230.

## PC-relative control addressing explicitly excluded

`(d16,PC)` and `(d8,PC,Xn)` are read-only addressing modes and cannot
serve as a `BCHG`/`BCLR`/`BSET` destination at all (their own write
step would be meaningless - the effective address is computed relative
to `pc`, which has no writable backing memory in the conventional
sense the MC68000's own instruction set defines for these modes). Only
`BTST` could theoretically use them, since it never writes back, but
this Release deliberately does NOT batch that asymmetric case in with
the other six data-alterable submodes - it is left for a future
Release's own dedicated Gate 0, since assuming it "just works" by
analogy without independently re-deriving PC-relative addressing's own
base-computation rules (already established for LEA/PEA at R0241/
R0242, but not yet cross-checked against Bit Manipulation's own
opcode shape) would violate this project's own "re-derive, don't
assume" discipline.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all 24 of this Release's
own new opcode values before writing any code.

## What remains deferred

PC-relative control addressing (for BTST only). The immediate-bit-
number form's own Memory `<ea>` destinations, any submode.
