# Technical Specification — ADDQ.B/W #<data>,Dn Semantics
Release: R0226_CPU_Addq_Byte_Word

## Objective
Derive ADDQ.B/W #<data>,Dn's encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding

Same general ADDQ format as R0225 - only the size field (bits 8-6)
differs: `000`=byte, `001`=word (`010`=long, R0225's own
`AM_CPU_OPCODE_ADDQ_L_DN`):

```
ADDQ.B #<data>,Dn: 0101 ddd 000 000 RRR
ADDQ.W #<data>,Dn: 0101 ddd 001 000 RRR
```

`AM_CPU_OPCODE_ADDQ_B_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_B_DN_MATCH = 0x5000`.
`AM_CPU_OPCODE_ADDQ_W_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_DN_MATCH = 0x5040`.

Verified concretely: `ADDQ.B #1,D3` (data field=001, dst=011) =
`0101 001 000 000 011` = `0x5203`. `0x5203 & 0xF1F8 == 0x5000`. Y.
`ADDQ.W #1,D3` = `0x5243`. `0x5243 & 0xF1F8 == 0x5040`. Y.

## GENUINELY NEW: does "ADDQ to An" exist at byte width?

Re-derived from the Motorola PRM/Musashi source rather than assumed
from R0225's own `.W`/`.L` findings: **NO** — address registers cannot
hold byte quantities on real MC68000 hardware, the same fact MOVE.B's
own R0009 and ADD.B's own R0013 each already established for their own
mnemonics. ADDQ.B's own mode-001 slot (e.g. `0x5208`) is therefore a
RESERVED/ILLEGAL opcode pattern, not a real adjacent mnemonic - real
silicon traps as Illegal Instruction. This project doesn't yet
generate that exception (deferred, unchanged posture) - both this
case and the genuine `.W`-width "ADDQ to An" adjacency surface
identically as `AM_ERROR_OPCODE_NOT_IMPLEMENTED` here, but the
underlying fact differs and is documented precisely, mirroring
MOVE.B's/MOVE.W's own R0009 documentation of the identical distinction
for MOVEA.

Both are correctly excluded by the masks (mode field fixed at `000`)
regardless of which underlying reason applies - confirmed by two
dedicated regression tests, one per size (`0x5208` for byte,
`0x5248` for word).

## CCR effects — narrow-width, pixel-identical to ADD.B/W Dn,Dn's own formula (R0013)

All arithmetic (sum, overflow, carry) computed at the narrow width
itself (byte: sign bit `0x80`, width `0xFF`; word: sign bit `0x8000`,
width `0xFFFF`), not derived from a 32-bit computation, exactly as
`handle_add_b_dn_dn`/`handle_add_w_dn_dn` already established. The
quick data value is substituted for the second Dn's own value at each
width. The destination's stale upper bits (24 for byte, 16 for word)
are preserved on write - there is no "source's stale bits" concern
this Release, since ADDQ has no source register at all.

## RE-VERIFIED: V and C can never both be set, at byte and word width too

The same underlying reason from R0225 (`.L` size) applies unchanged:
the quick data value is always in `[1,8]`, always positive, always
small relative to either narrow width too. Re-proven, not just
argued, by two additional dedicated boundary-sweep regression tests:

- `test_addq_b_v_and_c_are_never_both_set` sweeps every quick-data
  value across the tightest BYTE boundary (`0x78`-`0x87`).
- `test_addq_w_v_and_c_are_never_both_set` sweeps every quick-data
  value across the tightest WORD boundary (`0x7FF8`-`0x8007`).

## What remains deferred

SUBQ.B/W (the mirrored arithmetic instruction); ADDQ to An at either
size; any memory-addressing-mode form of ADDQ; odd-`pc` Address Error
checking (unchanged posture).
