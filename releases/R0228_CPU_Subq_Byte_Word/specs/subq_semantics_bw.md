# Technical Specification — SUBQ.B/W #<data>,Dn Semantics
Release: R0228_CPU_Subq_Byte_Word

## Objective
Derive SUBQ.B/W #<data>,Dn's encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding

Same general ADDQ/SUBQ format as R0227 - only the size field (bits
8-6) differs: `100`=byte, `101`=word (`110`=long, R0227's own
`AM_CPU_OPCODE_SUBQ_L_DN`):

```
SUBQ.B #<data>,Dn: 0101 ddd 100 000 RRR
SUBQ.W #<data>,Dn: 0101 ddd 101 000 RRR
```

`AM_CPU_OPCODE_SUBQ_B_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_B_DN_MATCH = 0x5100`.
`AM_CPU_OPCODE_SUBQ_W_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_DN_MATCH = 0x5140`.

Verified concretely: `SUBQ.B #1,D3` (data field=001, dst=011) =
`0101 001 100 000 011` = `0x5303`. `0x5303 & 0xF1F8 == 0x5100`. Y.
`SUBQ.W #1,D3` = `0x5343`. `0x5343 & 0xF1F8 == 0x5140`. Y.

## GENUINELY NEW: does "SUBQ to An" exist at byte width?

Re-derived from the Motorola PRM/Musashi source rather than assumed
from ADDQ.B's own R0226 finding: **NO** — address registers cannot
hold byte quantities on real MC68000 hardware, the identical
underlying fact ADDQ.B's own mode-001 exclusion already relied on
(this is a property of the `An` register file itself, not specific to
addition vs. subtraction). SUBQ.B's own mode-001 slot (e.g. `0x5308`)
is therefore also a RESERVED/ILLEGAL opcode pattern, not a real
adjacent mnemonic. Both this case and the genuine `.W`-width
"SUBQ to An" adjacency (`0x5348`) surface identically as
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` here.

Both are correctly excluded by the masks (mode field fixed at `000`)
regardless of which underlying reason applies - confirmed by two
dedicated regression tests, one per size.

## CCR effects — narrow-width, pixel-identical to SUB.B/W Dn,Dn's own formula (R0014)

All arithmetic (difference, overflow, borrow) computed at the narrow
width itself (byte: sign bit `0x80`, width `0xFF`; word: sign bit
`0x8000`, width `0xFFFF`), not derived from a 32-bit computation,
exactly as `handle_sub_b_dn_dn`/`handle_sub_w_dn_dn` already
established. The quick data value is substituted for the source Dn's
own value at each width. The destination's stale upper bits (24 for
byte, 16 for word) are preserved on write.

**Test-authoring pitfall caught during Gate 4** (not a code bug, a
test bug): the initial `test_subq_b_targets_correct_register_only`/
`test_subq_w_targets_correct_register_only` checks computed the
expected value via a full 32-bit subtraction
(`0xDEAD0004u - 5u = 0xDEADFFFFu`) instead of the correct narrow-width
wraparound (byte: `0x04 - 5 = 0xFF`, giving `0xDEAD00FF`; word:
`0x0004 - 5 = 0xFFFF`, giving `0xDEADFFFF` - which happens to coincide
with the wrong 32-bit-subtraction answer at word width only, masking
the byte-width bug until the byte test's own distinct failure exposed
it). Caught immediately via the first `./build/test_cpu_subq` run
showing two `[FAIL]`s; corrected before proceeding to the full
`verify` target.

## RE-VERIFIED: V and C can never both be set, at byte and word width too

The same underlying reason from R0227 (`.L` size) applies unchanged:
the quick data value is always in `[1,8]`, always positive, always
small relative to either narrow width too. Re-proven, not just
argued, by two additional dedicated boundary-sweep regression tests:

- `test_subq_b_v_and_c_are_never_both_set` sweeps every quick-data
  value across the tightest BYTE boundary (`0x80`-`0x8F`).
- `test_subq_w_v_and_c_are_never_both_set` sweeps every quick-data
  value across the tightest WORD boundary (`0x8000`-`0x800F`).

## TWO files needed correction, not one

`test_cpu_subq.c` (R0227) defined `OPCODE_SUBQ_B_SHAPE`/
`OPCODE_SUBQ_W_SHAPE` (`0x5100`/`0x5140`, data field=0 meaning quick
data 8) as its own "not yet implemented" misdecode regressions -
updated in place to assert SUBQ.B's/SUBQ.W's own real effect.

Independently, `test_cpu_addq.c` (R0226) ALSO defined SUBQ.B/W-shaped
misdecode regressions (`0x5300`/`0x5340`, data field=1) for the
symmetric reason: proving ADDQ's own mask doesn't misdecode a
SUBQ-shaped opcode. This second invalidation was caught by the full
`verify` target (not anticipated in R0227's own Gate 0 notes beyond a
general warning to "check proactively") - a genuine example of why
Gate 4's full regression run remains load-bearing even when Gate 0
tries to anticipate cross-file consequences in advance.

## What remains deferred

SUBQ to An at either size; any memory-addressing-mode form of SUBQ;
odd-`pc` Address Error checking (unchanged posture).
