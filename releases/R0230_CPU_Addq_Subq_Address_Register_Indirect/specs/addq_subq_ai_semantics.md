# Technical Specification — ADDQ/SUBQ #<data>,(An) Semantics
Release: R0230_CPU_Addq_Subq_Address_Register_Indirect

## Objective
Derive ADDQ.L #<data>,(An) and SUBQ.L #<data>,(An)'s encoding and CCR
effects precisely enough to implement and test them without ambiguity,
per Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding

Same general ADDQ/SUBQ format, mode `010` (Address Register Indirect)
instead of `000` (Dn direct) or `001` (An direct):

```
ADDQ.L #<data>,(An): 0101 ddd 010 010 AAA
SUBQ.L #<data>,(An): 0101 ddd 110 010 AAA
```

`AM_CPU_OPCODE_ADDQ_L_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_AI_MATCH = 0x5090`.
`AM_CPU_OPCODE_SUBQ_L_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_AI_MATCH = 0x5190`.

Each derived from the corresponding Dn-destination MATCH via the
`+0x0010` mode-field step (mode `010` instead of `000`), the same
`mode_value * 8` arithmetic EOR's own R0211 established for this
identical mechanism. Verified concretely: `ADDQ.L #1,(A3)` (data
field=001, An=011) = `0101 001 010 010 011` = `0x5293`.
`0x5293 & 0xF1F8 == 0x5090`. Y.

## GENUINELY DIFFERENT CCR SHAPE from R0229's own An-direct form

Confirmed via direct Musashi inspection (`M68KMAKE_OP(addq, 32, .,
.)`):

```c
uint ea = M68KMAKE_GET_EA_AY_32;
uint dst = m68ki_read_32(ea);
uint res = src + dst;

FLAG_N = NFLAG_32(res);
FLAG_V = VFLAG_ADD_32(src, dst, res);
FLAG_X = FLAG_C = CFLAG_32(src, dst, res);
FLAG_Z = MASK_OUT_ABOVE_32(res);

m68ki_write_32(ea, FLAG_Z);
```

Full CCR computation (N/Z/V/C/X) — this is the SAME shape
`handle_add_l_dn_dn`'s own R0010 formula already established, reused
unchanged with the quick data value substituted for the second Dn's
own value. The "flag untouched" behavior R0229 established is
SPECIFIC to the An-DIRECT destination-register form (mode `001`), not
a general ADDQ/SUBQ quality — re-confirmed here rather than assumed to
extend to every ADDQ/SUBQ form.

## Read-modify-write, single direction

Mirrors EOR's own R0211 finding for this identical mechanism: ADDQ's/
SUBQ's own `<ea>` form is always a destination (`<ea> = <ea> +
quick_data`, or `- quick_data` for SUBQ), never a source into a Dn —
there is no "read `<ea>` into Dn" direction to also implement, since
the quick data is embedded directly in the opcode word.

## TWO fallible Memory operations

Destination read, then destination write — no extension word at this
mechanism (the quick data lives inside the opcode word itself). The
same count EOR's own R0211 and every prior `<ea>`-write-direction
mnemonic established at Address Register Indirect. In this project's
own flat Memory model, the read and write at the identical address
share one bounds check — a genuinely separate write-only failure
point does not exist (re-confirmed by
`test_addq_l_ai_write_failure_leaves_cpu_and_memory_completely_unchanged`,
which actually proves the SUCCESS path).

## A7 aliasing

NOT APPLICABLE at Address Register Indirect itself (no auto-modify),
but APPLICABLE as the base-register role: `read_address_register`
correctly resolves An=A7 to usp/ssp depending on privilege mode, the
same shape every prior `<ea>` mechanism using an An base register
established. Exercised in both privilege modes.

## GENUINELY NEW STRUCTURAL FACT: V and C never both set, re-confirmed at the `<ea>` memory-destination form

The same underlying reason from R0225/R0227 (Dn-direct) applies
unchanged: the quick data operand is always positive and small (1-8),
so ADDQ's positive-overflow case can never also carry, and SUBQ's
negative-destination-overflow case can never also borrow. Re-proven,
not just assumed to persist, by dedicated boundary-sweep regression
tests at this mechanism too.

## Non-collision with the Dn-direct and An-direct forms

Confirmed by dedicated regressions: an ADDQ.L Dn,Dn-shaped opcode
(mode `000`, R0225's own real encoding) and an ADDQ.L #<data>,An-shaped
opcode (mode `001`, R0229's own real encoding, flag-untouched) both
still decode through their OWN handlers, not misrouted through the
new AI handler — the An-direct check additionally confirms the CCR
stays completely untouched after execution, proving the correct
(flag-untouched) handler actually ran rather than the new
full-CCR AI handler.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (a natural "second wave");
every other addressing-mode mechanism (Postincrement, Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long); PC-relative and
Immediate forms (permanently invalid as a destination); odd-`pc`
Address Error checking.
