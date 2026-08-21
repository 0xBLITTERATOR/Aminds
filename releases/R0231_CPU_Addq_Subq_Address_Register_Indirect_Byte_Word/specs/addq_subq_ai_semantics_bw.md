# Technical Specification — ADDQ/SUBQ #<data>,(An) Byte/Word Semantics
Release: R0231_CPU_Addq_Subq_Address_Register_Indirect_Byte_Word

## Objective
Derive ADDQ.B/W and SUBQ.B/W #<data>,(An)'s encoding and CCR effects
precisely enough to implement and test them without ambiguity, per
Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding

Same general format as R0230's own `.L` forms - only the size field
differs:

```
ADDQ.B #<data>,(An): 0101 ddd 000 010 AAA
ADDQ.W #<data>,(An): 0101 ddd 001 010 AAA
SUBQ.B #<data>,(An): 0101 ddd 100 010 AAA
SUBQ.W #<data>,(An): 0101 ddd 101 010 AAA
```

`AM_CPU_OPCODE_ADDQ_B_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_B_AI_MATCH = 0x5010`.
`AM_CPU_OPCODE_ADDQ_W_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_AI_MATCH = 0x5050`.
`AM_CPU_OPCODE_SUBQ_B_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_B_AI_MATCH = 0x5110`.
`AM_CPU_OPCODE_SUBQ_W_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_AI_MATCH = 0x5150`.

Each the corresponding Dn-destination byte/word MATCH (R0226/R0228)
`+0x0010` (mode `010` instead of `000`), the same mode-step arithmetic
R0230 established at `.L` size. Verified concretely: `ADDQ.B #1,(A3)`
(data field=001, An=011) = `0101 001 000 010 011` = `0x5213`.
`0x5213 & 0xF1F8 == 0x5010`. Y.

## CCR — reuses R0013's/R0014's own partial-width formula, NOT R0230's own full-32-bit formula, NOT R0018's EOR formula

All arithmetic computed at the narrow width itself (byte: sign bit
`0x80`, width `0xFF`; word: sign bit `0x8000`, width `0xFFFF`), the
same shape `handle_add_b_dn_dn`/`handle_add_w_dn_dn` (R0013) and
`handle_sub_b_dn_dn`/`handle_sub_w_dn_dn` (R0014) already established
for the Dn-direct byte/word forms — just now reading/writing through
`<ea>` (`am_memory_read8`/`read16`/`write8`/`write16`) instead of a
register slice. This citation was explicitly watched for and avoided,
per the trap flagged at R0230's own Gate 0.

## TWO fallible Memory operations per size

Destination read, then destination write — no extension word, the
same count R0230 established at `.L` size and EOR's own R0212
established at this identical mechanism.

## A7 aliasing

NOT APPLICABLE at Address Register Indirect itself, APPLICABLE as the
base-register role — re-confirmed at each size via
`read_address_register`, exercised in both privilege modes.

## RE-CONFIRMED: V and C never both set, at byte width too

The same underlying reason from R0225/R0227/R0230 applies unchanged.
Re-proven by dedicated boundary-sweep regression tests at byte width
for both mnemonics (word width was already proven identical in shape
by R0226's/R0228's own Dn-direct word-width sweep — not re-swept here
to avoid pure duplication, since the `<ea>` form's own `.L`-width
sweep at R0230 already confirmed the mechanism-level transition
doesn't change the underlying reachability argument).

## Non-collision with the `.L` `<ea>` shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L `#<data>,(An)`-
shaped opcode (R0230's own real encoding) still decodes through its
OWN 32-bit-wide handler, not misrouted through this Release's new
byte/word handlers.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values (`0x5010`, `0x5050`, `0x5110`,
`0x5150`) before writing any code. Unlike R0227's/R0228's own
experience (where the Dn-direct byte/word wave invalidated existing
placeholder regressions in both files), this mechanism's own byte/word
wave introduces genuinely NEW opcode values that no prior Release had
any reason to reference as a placeholder — R0230 only established the
`.L` shape, and no test file speculatively encoded the byte/word `<ea>`
shapes in advance.

## What this closes

Address Register Indirect is now CLOSED entirely for both ADDQ and
SUBQ, at all three sizes (R0230-R0231) — the first of ADDQ's/SUBQ's
own seven expected `<ea>` mechanisms to reach full closure, mirroring
EOR's own R0211-R0212 closure of this identical mechanism.

## What remains deferred

Every other addressing-mode mechanism (Postincrement, Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long); PC-relative and
Immediate forms (permanently invalid as a destination); odd-`pc`
Address Error checking.
