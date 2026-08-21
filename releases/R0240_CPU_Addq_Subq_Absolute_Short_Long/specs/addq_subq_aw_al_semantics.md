# Technical Specification — ADDQ/SUBQ Absolute Short / Absolute Long Semantics
Release: R0240_CPU_Addq_Subq_Absolute_Short_Long

## Objective
Derive ADDQ/SUBQ `#<data>,(xxx).W` and `#<data>,(xxx).L`'s encoding
and CCR effects precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience"), at all three sizes, for both mnemonics, in one batched
Release per Francesco's CPU Architecture Release Optimization
Protocol.

## Encoding — MASK is 0xF1FF, not 0xF1F8

Mode `111`, register fixed at `000` (Absolute Short) or `001`
(Absolute Long) — NOT wildcarded, unlike every prior `<ea>` mechanism
(Address Register Indirect through Indexed), which wildcarded the
register field for the target `An`. Re-confirmed by direct inspection
of `AM_CPU_OPCODE_EOR_B_DN_AW_MASK == 0xF1FF` (EOR's own R0222 byte/
word constant).

```
ADDQ.B #<data>,(xxx).W: 0101 ddd 000 111 000, + 16-bit absolute address
ADDQ.W #<data>,(xxx).W: 0101 ddd 001 111 000, + 16-bit absolute address
ADDQ.L #<data>,(xxx).W: 0101 ddd 010 111 000, + 16-bit absolute address
ADDQ.B #<data>,(xxx).L: 0101 ddd 000 111 001, + 32-bit absolute address
ADDQ.W #<data>,(xxx).L: 0101 ddd 001 111 001, + 32-bit absolute address
ADDQ.L #<data>,(xxx).L: 0101 ddd 010 111 001, + 32-bit absolute address
```
(SUBQ: bit 8 set, `+0x0100` from each ADDQ MATCH, matching every prior
mechanism's own mnemonic bit.)

`MATCH` values, derived from the base `Dn`-direct MATCH per size
(`0x5000`/`0x5040`/`0x5080` for `.B`/`.W`/`.L`) plus the fixed
mode+register field (`111000` = `0x38` for AW, `111001` = `0x39` for
AL):

```
ADDQ_B_AW = 0x5038   ADDQ_B_AL = 0x5039
ADDQ_W_AW = 0x5078   ADDQ_W_AL = 0x5079
ADDQ_L_AW = 0x50B8   ADDQ_L_AL = 0x50B9
SUBQ_B_AW = 0x5138   SUBQ_B_AL = 0x5139
SUBQ_W_AW = 0x5178   SUBQ_W_AL = 0x5179
SUBQ_L_AW = 0x51B8   SUBQ_L_AL = 0x51B9
```

Cross-checked against Indexed's own MATCH (`+0x0008` per mode step,
`110`→`111` for AW): `0x50B0 + 0x08 == 0x50B8` ✓. AL is AW `+0x01`
(register `000`→`001`): `0x50B8 + 0x01 == 0x50B9` ✓.

## Absolute Short: sign-extended 16-bit address

Re-derived from `handle_eor_l_dn_aw`'s own R0221 source: a single
16-bit extension word is read at `pc + 2`, then sign-extended to a
32-bit address (`(uint32_t)(int32_t)(int16_t)ext_word`). `pc += 4`.

## Absolute Long: direct 32-bit address, NO sign-extension

Re-derived from `handle_eor_l_dn_al`'s own R0223 source: the full
32-bit address is read directly via a single `am_memory_read32` call
at `pc + 2` (covering both 16-bit extension words as one 32-bit
value) — no sign-extension needed, since it is already the full
address width. `pc += 6` — a NEW value, never used before in ADDQ's/
SUBQ's own history (every prior mechanism used `pc += 2` or `+= 4`).

## STILL THREE fallible Memory operations, at BOTH mechanisms

Extension-address read, destination read, destination write — matching
Displacement's and Indexed's own count exactly, despite Absolute
Long's own wider single-read extension step.

## NO register operand at all — the simplest `<ea>` shape of all seven

Neither mechanism reads ANY register (data or address) to compute the
destination address — the address comes entirely from the extension
word(s). This means NO A7-aliasing surface exists at all for these two
mechanisms, unlike every other `<ea>` mechanism this project has
implemented (which all read at least one address register).

## CCR — reuses the already-proven idioms unchanged

`.L` size reuses R0230's own full-32-bit `<ea>` formula
(`handle_addq_l_ai`'s own shape). `.B`/`.W` reuse R0231's own
partial-width idiom (`handle_addq_b_ai`'s/`handle_addq_w_ai`'s own
shape). Neither idiom required any modification for the address-
computation change.

## A known, permanent test-coverage limitation: sign-extension cannot be positively distinguished in-bounds

Absolute Short's own sign-extension only diverges from zero-extension
for extension-word values with bit 15 set (`0x8000`-`0xFFFF`). In a
real 32-bit address space, sign-extension correctly targets the "high"
memory region (e.g. `$FFxxxx` on real Amiga hardware); zero-extension
would incorrectly target `$0xxxxx`. This project's own host Memory
model is a flat 1024-byte buffer (`AM_MEMORY_INTERIM_SIZE`), so ANY
extension-word value with bit 15 set produces an out-of-bounds address
whether sign- or zero-extended (`0xFFFF8000`-`0xFFFFFFFF` vs
`0x00008000`-`0x0000FFFF` are both far past `0x3FF`), making the two
behaviors behaviorally indistinguishable via any in-bounds host test.
The implementation's own correctness here rests on direct code
inspection matching EOR's own already-proven R0221 formula bit-for-
bit, not on a host-observable positive test — flagged explicitly so
this is not silently assumed to be test-covered when read later.

## Non-collision with the Indexed shape and between AW/AL themselves

Confirmed by dedicated regressions: an Indexed-shaped opcode (R0238's
own real encoding, mode `110`) and an Absolute Long-shaped opcode
still decode through their own respective handlers when an Absolute
Short opcode is also present in the table.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for all twelve
of this Release's own new opcode values before writing any code.

## What remains deferred

PC-relative and Immediate forms (permanently invalid as a
destination — ADDQ's/SUBQ's own `<ea>` phase is now COMPLETE at seven
of seven valid mechanisms); odd-`pc` Address Error checking.
