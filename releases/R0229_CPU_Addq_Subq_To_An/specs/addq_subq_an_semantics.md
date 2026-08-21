# Technical Specification — ADDQ/SUBQ #<data>,An Semantics
Release: R0229_CPU_Addq_Subq_To_An

## Objective
Derive ADDQ.W/L #<data>,An and SUBQ.W/L #<data>,An's encoding and CCR
effects precisely enough to implement and test them without ambiguity,
per Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding

Same general ADDQ/SUBQ format as every prior Release, with mode fixed
at `001` (address register direct) instead of `000`:

```
ADDQ.W #<data>,An: 0101 ddd 001 001 AAA
ADDQ.L #<data>,An: 0101 ddd 010 001 AAA
SUBQ.W #<data>,An: 0101 ddd 101 001 AAA
SUBQ.L #<data>,An: 0101 ddd 110 001 AAA
```

`AM_CPU_OPCODE_ADDQ_W_AN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_AN_MATCH = 0x5048`.
`AM_CPU_OPCODE_ADDQ_L_AN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_AN_MATCH = 0x5088`.
`AM_CPU_OPCODE_SUBQ_W_AN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_AN_MATCH = 0x5148`.
`AM_CPU_OPCODE_SUBQ_L_AN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_AN_MATCH = 0x5188`.

Each derived from the corresponding Dn-destination MATCH via the
`+0x0008` mode-field step (mode `001` instead of `000`, occupying bits
5-3). Verified concretely: `ADDQ.W #1,A3` (data field=001, An=011) =
`0101 001 001 001 011` = `0x5253`. `0x5253 & 0xF1F8 == 0x5048`. Y.

## NO BYTE FORM EXISTS AT ALL

Re-confirmed, not assumed, from the Motorola PRM / Musashi source:
address registers cannot hold byte quantities on real MC68000
hardware, the same fact ADDQ.B's own R0226 and SUBQ.B's own R0228
already established for their own mode-001 exclusions. Mode `001` at
byte size (`000` size field) remains a RESERVED/ILLEGAL pattern,
unrelated to this Release - `0x5208` (ADDQ) and `0x5308` (SUBQ)
correctly remain `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.

## GENUINELY NEW STRUCTURAL FACT: the word-size form updates the FULL 32-bit address register

Confirmed via direct Musashi inspection (`M68KMAKE_OP(addq, 16, .,
a)` / `(., 32, ., a)`, and the `subq` equivalents):

```c
uint* r_dst = &AY;
*r_dst = MASK_OUT_ABOVE_32(*r_dst + (((REG_IR >> 9) - 1) & 7) + 1);
```

This is the ENTIRE handler body for BOTH the `.W` and `.L` forms -
`MASK_OUT_ABOVE_32` operates on the complete 32-bit value regardless
of size. Unlike every Dn-destination `.W` handler in this project
(which preserves the destination's stale upper 16 bits), real MC68000
hardware always manipulates address registers as full 32-bit values;
the size field for address-register-destination arithmetic
distinguishes only whether a `<ea>`-sourced SOURCE operand would need
sign-extension from 16 to 32 bits before the add/subtract - a question
that does not even arise here since the quick data source is already
a small unsigned value (1-8), never negative.

**CONSEQUENCE**: `handle_addq_w_an` and `handle_addq_l_an` (and their
SUBQ counterparts) compute IDENTICALLY - the only difference between
the `.W` and `.L` table rows is which opcode bit pattern dispatches to
them, not any difference in arithmetic width. Confirmed by a dedicated
test (`test_addq_w_an_and_addq_l_an_compute_identically`) comparing
both forms against the same starting value.

Each is still given its own handler function, per this project's own
consistent "one handler per table row" convention (no two table rows
share a function pointer anywhere else in `am_cpu.c`) - not a shared/
parameterized helper, which would be the first instance of that
pattern in this project and is not justified by only two callers
(Manifest Sec 4.6).

## THE CCR IS COMPLETELY UNTOUCHED

Confirmed via direct Musashi inspection: the handler body above
contains no `FLAG_*` assignment at all, only the register write. This
is this project's own FIRST handler to write zero flag bits - every
prior handler has always computed N/Z at minimum. Proven, not merely
asserted, by dedicated tests that deliberately choose starting values
which WOULD set every flag bit on a Dn destination (e.g.
`0xFFFFFFFF + 1` wrapping to zero, which would set both N and C/X on
any Dn-destination ADD/SUB) and confirm the CCR is byte-for-byte
unchanged regardless.

## A7 aliasing

Reuses `read_address_register`/`write_address_register` (R0025/R0029)
unchanged - the same helpers every `<ea>`-mode instruction touching an
An register has used since MOVE's own `<ea>` phase began, re-confirmed
applicable here despite this being a destination-register-DIRECT form,
not a memory-addressing mode. Exercised in both privilege modes
(`test_addq_l_an_uses_usp_for_a7_in_user_mode`/
`test_addq_l_an_uses_ssp_for_a7_in_supervisor_mode`, and the SUBQ
equivalents).

## Why word and long were bundled into one Release

Every prior ADDQ/SUBQ Release split `.L` from `.B/W` because the
narrower sizes genuinely computed differently (partial-width reads/
writes, narrower CCR arithmetic). Here, `.W` and `.L` compute
IDENTICALLY (see above) - splitting them into separate Releases would
have been artificial isolation of two forms with zero semantic
difference, not a genuine "isolate the new mechanism" boundary the way
R0010's own ADD.L-alone-first precedent was.

## What remains deferred

ADDQ.B/SUBQ.B to An (doesn't exist on real hardware); MOVEA, ADDA,
SUBA (still deferred, unchanged posture); any memory-addressing-mode
form of ADDQ/SUBQ; odd-`pc` Address Error checking.
