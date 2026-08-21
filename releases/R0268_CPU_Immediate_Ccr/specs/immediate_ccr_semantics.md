# Technical Specification — Immediate-CCR Semantics
Release: R0268_CPU_Immediate_Ccr

## Objective
Derive the encoding and CCR effects of `ANDI/ORI/EORI #imm,CCR`
precisely enough to implement and test them without ambiguity, per
Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Why three mnemonics were batched together

Structurally identical: same top-byte-plus-fixed-low-byte encoding
shape, same register-field-free `MASK=0xFFFF`, same immediate-fetch
idiom, same "result becomes CCR directly" semantics — differing only
in the bitwise operator applied. Batching mirrors the Release
Optimization Protocol's own "batch aggressively when a pattern is
proven" clause at full strength, the same shape R0266 already applied
to these same three mnemonics' own Dn-only forms.

## Encoding

Each mnemonic's own already-established top byte (ORI=`0x00`,
ANDI=`0x02`, EORI=`0x0A`, from R0266) combines with the fixed low byte
`0x3C` (mode `111`, register field `100`) — CCR is a special fixed
destination on real 68000 hardware, not reached through the general
`<ea>` mechanism every other memory-form instruction in this codebase
uses.

```
ORI  #imm,CCR: MASK 0xFFFF, MATCH 0x003C
ANDI #imm,CCR: MASK 0xFFFF, MATCH 0x023C
EORI #imm,CCR: MASK 0xFFFF, MATCH 0x0A3C
```

`MASK=0xFFFF` (not `0xFFF8`) because there is no register or
mode-selecting field left anywhere in the opcode word once the CCR
destination is fixed — the same shape already established for CLR's/
NOT's own AW/AL forms (R0264) and CMPI's own AW/AL forms (R0267).

## The key architectural distinction from the Dn-only forms

R0266's own `ANDI/ORI/EORI #imm,Dn` handlers compute N/Z from the
bitwise result and unconditionally clear V/C, leaving X untouched —
that is CMP-family-adjacent CCR bookkeeping layered ON TOP of a
register write. The CCR forms have NO SUCH LAYERING: there is no
separate "result" being written to a destination while flags get
derived as a side effect. The immediate byte is bitwise-combined
directly with the CCR's own current low byte, and the combined value
IS the entire new CCR — covering all five condition bits (X=`0x10`,
N=`0x08`, Z=`0x04`, V=`0x02`, C=`0x01`, confirmed against the header's
own `AM_CPU_SR_*` constants) in one step, not derived from any other
operation's own flag formula.

Only the LOW byte of `cpu->sr` may ever change. The upper byte (Trace,
Supervisor, IPL) is preserved exactly, since this codebase's own
`am_cpu_t.sr` field is a single `uint16_t` combining the system byte
and the CCR low byte — architecturally the same two-sided
partial-width idiom ADD.B/W Dn,Dn (R0013) and ANDI's/ORI's/EORI's own
R0266 Dn-only handlers already established, applied here to `cpu->sr`
instead of `cpu->d[reg]`.

## Proving the distinction, not just asserting it

Each of the three extended test files carries a dedicated test
(`test_{ori,andi,eori}_ccr_result_becomes_ccr_directly`) constructing
a CCR/immediate combination where the CORRECT "whole byte replaced by
the bitwise combination" formula and a WRONG "compute the combination
but then unconditionally clear V/C anyway" formula (a plausible
mistake if the Dn-only forms' own handler body were copy-pasted
without adjustment) produce OBSERVABLY DIFFERENT results:

- **ORI**: CCR `= 0x11` (X, C), immediate `= 0x02` (V). Correct:
  `0x11 | 0x02 = 0x13` (X, V, C). Wrong (V/C force-cleared after):
  `0x13 & ~0x03 = 0x10` (X only).
- **ANDI**: CCR `= 0x1F` (all five bits), immediate `= 0x03` (V, C).
  Correct: `0x1F & 0x03 = 0x03` (V, C). Wrong: `0x03 & ~0x03 = 0x00`
  (nothing).
- **EORI**: CCR `= 0x11` (X, C), immediate `= 0x03` (V, C). Correct:
  `0x11 ^ 0x03 = 0x12` (X, V; C cleared by the XOR itself). Wrong:
  `0x12 & ~0x03 = 0x10` (X only).

Each pair of outcomes differs, so these tests would fail loudly had
the Dn-only forms' own V/C-clear step been mistakenly carried over.

## Why the SR forms are excluded, not just deferred casually

`ANDI/ORI/EORI #imm,SR` are architecturally identical to the CCR forms
in every respect EXCEPT one: they are privileged (supervisor-only)
instructions on real hardware, and affect the ENTIRE status register
(system byte included), not just the low byte. This codebase has ZERO
privilege-checking or trap-on-privilege-violation machinery anywhere —
confirmed via `grep` across `am_cpu.c` before this Release was even
scoped, not merely assumed absent. Implementing the SR forms without
that machinery would mean either silently allowing user-mode code to
modify the system byte (a real accuracy gap the Manifest's own Sec
4.2/20.2 priorities explicitly argue against) or building throwaway
privilege-check logic that would need to be redone properly once real
exception/interrupt architecture work begins. Both paths are worse
than deferring the SR forms together with that future work.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all three new MATCH values
before writing any code: zero hits. `grep`'d the entire test tree for
the same three values before writing any test code: zero hits — no
pre-existing regression tests required updating.
