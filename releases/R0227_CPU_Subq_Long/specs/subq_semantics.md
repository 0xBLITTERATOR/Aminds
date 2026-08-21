# Technical Specification — SUBQ.L #<data>,Dn Semantics
Release: R0227_CPU_Subq_Long

## Objective
Derive SUBQ.L #<data>,Dn's encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding

Same general ADDQ/SUBQ format as R0225/R0226, with bit 8 set (`1`, vs
ADDQ's `0`) as the discriminator, confirmed via direct inspection of
the cached Musashi source (`m68k_in.c`, `M68KMAKE_OP(subq, ...)`
handler family):

```
SUBQ.L #<data>,Dn: 0101 ddd 110 000 RRR
```

`ddd` (bits 11-9) = the quick data field (1-8, `0` means `8`, same
rule as ADDQ). `RRR` (bits 2-0) = destination data register.

`AM_CPU_OPCODE_SUBQ_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_DN_MATCH = 0x5180`.

Verified concretely: `SUBQ.L #1,D3` (data field=001, dst=011) =
`0101 001 110 000 011` = `0x5383`. `0x5383 & 0xF1F8 == 0x5180`. Y.

## OPERAND ORDER — confirmed, not assumed from ADDQ's own shape

Direct inspection of `M68KMAKE_OP(subq, 32, ., d)`:

```c
uint* r_dst = &DY;
uint src = (((REG_IR >> 9) - 1) & 7) + 1;
uint dst = *r_dst;
uint res = dst - src;
```

`dst` is the register's own PRIOR value; `src` is the quick data
field. The operation is `Dn - data -> Dn`, the SAME
"destination is the real accumulator" shape `handle_sub_l_dn_dn`
(R0011) already established for SUB.L Dn,Dn - NOT `data - Dn`. This
was explicitly re-verified rather than assumed by analogy with ADDQ's
own commutative operation (addition doesn't have an operand-order
question the way subtraction does).

## CCR effects — pixel-identical to SUB.L Dn,Dn's own formula (R0011)

- **N**: set if the 32-bit result is negative (bit 31 set).
- **Z**: set if the 32-bit result is exactly zero.
- **V** (overflow): `((a^b) & (a^result) & 0x80000000) != 0` - note
  the MISSING `~` compared to ADDQ's own formula, the same
  non-negated-vs-negated distinction `handle_sub_l_dn_dn`'s own R0011
  docs already drew relative to `handle_add_l_dn_dn`. `b` = the quick
  data value.
- **C** (borrow): `a < b` (plain unsigned comparison - no 64-bit
  widening needed, the same simplicity R0011's own docs noted for
  SUB's borrow versus ADD's carry).
- **X**: set identically to C.

## GENUINELY NEW STRUCTURAL FACT: V and C can never both be set (symmetric to R0225's own ADDQ.L finding)

Re-derived (not assumed) from SUBQ's own formulas: because the quick
data value `b` is always in `[1,8]` (always positive, always small):

- Overflow (`V=1`) requires `a` and `b` to have DIFFERENT signs
  (SUB's own overflow condition, per the non-negated XOR term) AND the
  result's sign to differ from `a`'s. Since `b` is always positive,
  a different sign means `a` must be NEGATIVE (bit 31 set).
- Borrow (`C=1`) requires `a < b` as an UNSIGNED comparison. A
  negative `a` (bit 31 set) is, read as unsigned, always
  `>= 0x80000000` - far larger than any `b` in `[1,8]` - so `a` can
  NEVER be unsigned-less-than `b` whenever overflow is even possible.

Therefore `V=1` structurally implies `C=0` for SUBQ.L, the exact
mirror-image argument to R0225's own ADDQ.L finding (there, a
positive-overflow `a` near the top of the positive range can never
carry out of bit 31; here, a very-negative `a` can never be unsigned-
less-than a small positive `b`).

This is proven, not merely argued, by
`test_subq_l_v_and_c_are_never_both_set` in `test_cpu_subq.c`, which
sweeps every quick-data value (1-8) across the tightest boundary where
overflow is reachable (`0x80000000`-`0x8000000F`) and confirms `V` and
`C` are never simultaneously observed.

## No two-real-operand semantics quirk

Same as ADDQ.L (R0225): SUBQ has only ONE register operand - the
quick data is embedded directly in the opcode word.

## ONE fallible operation: none

Dn-direct has no Memory access — `(void)memory` in the handler body.
`pc += 2` (opcode word only, no extension words).

## No MOVEA/ADDA-style adjacency hazard, BY DELIBERATE EXCLUSION

Mirrors ADDQ's own R0225 exclusion exactly: "SUBQ to An" (mode `001`)
is real hardware's own structurally different, no-CCR-effect form,
left as a tracked, not-yet-implemented gap. `MASK=0xF1F8` fixes the
mode field at exactly `000`, so a SUBQ-to-An-shaped opcode (`0x5388`)
correctly does not match here.

## Planned correction to test_cpu_addq.c

`test_cpu_addq.c` (R0225) already defined `OPCODE_SUBQ_L_SHAPE`
(`0x5380`, data field=1, dst=D0) as a misdecode-regression opcode
asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. It is now a real, legal
`SUBQ.L #1,D0` encoding. The corresponding test is updated in place to
assert SUBQ.L's own real effect (D0 decrements by 1), while still
proving ADDQ.L's own mask does not match it - the same "keep the name
and purpose, update the assertion" pattern `test_cpu_add.c` used for
its own R0010→R0013 transition. A new dedicated regression
(`test_subq_does_not_disturb_addq_l_real_opcode`) in `test_cpu_subq.c`
closes the loop from the other direction, confirming ADDQ.L's own
pre-existing real opcode still decodes correctly alongside SUBQ's new
table row.

## What remains deferred

SUBQ.B/SUBQ.W (a natural "second wave", mirroring ADDQ.L→ADDQ.B/W's
own R0225→R0226 precedent); SUBQ to An (a different mnemonic entirely,
no CCR effect); any memory-addressing-mode form of SUBQ; odd-`pc`
Address Error checking (unchanged posture).
