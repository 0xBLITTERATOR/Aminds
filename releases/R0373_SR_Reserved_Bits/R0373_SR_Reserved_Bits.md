# R0373 — The Status Register's Reserved Bits Are Not Storage

**Status:** FROZEN — **Date:** 2026-08-25
**New ADR:** none.

## 1. The defect

The MC68000's status register implements T (15), S (13), the interrupt
mask I2-I0 (10-8) and the condition codes X N Z V C (4-0). The other
six bits do not exist.

**MC68000 User's Manual, Section 2, verbatim:**

> "Bits 5, 6, 7, 11, 12, and 14 are undefined and reserved for future
> expansion"

and the M68000 Reference Manual, on MOVE from SR:

> "Unimplemented bits are read as zeros."

This model treated the CCR as eight bits wide and the SR as sixteen, so
a write that set a reserved bit stored it and read it back. Thirty write
sites were affected: RTE, RTR, STOP, MOVE to SR, MOVE to CCR, and the
ANDI/ORI/EORI to SR and to CCR forms.

## 2. The fix

Two constants in `include/aminds/am_cpu.h`, carrying the citation:

```c
#define AM_CPU_SR_IMPLEMENTED  ((uint16_t)0xA71Fu)  /* T, S, I2-I0, X N Z V C */
#define AM_CPU_CCR_IMPLEMENTED ((uint16_t)0x001Fu)  /* X N Z V C */
```

Every status-register write **from data** now goes through one of them.
Writes that only set or clear individual named flags cannot introduce a
reserved bit and are untouched.

## 3. Result

| family | sr before | sr after |
|---|---|---|
| ORItoCCR | 324 | **2500** |
| EORItoCCR | 311 | **2500** |
| ANDItoCCR | 2500 | 2500 |
| MOVEtoSR / MOVEtoCCR / MOVEfromSR | — | **2500** each |
| ANDItoSR / ORItoSR / EORItoSR | — | **2500** each |
| RTR | 201 | **1615** |
| RTE | 1294 | **2025** |

**Nine SR-writing families now agree with the reference corpus on all
2,500 cases each.** ANDI to CCR was already right for a reason worth
recording: AND can only clear bits, so it could never introduce one.

RTR and RTE improve but do not reach 2,500. Their remaining shortfall is
**not** this defect: every residual RTR case has an **odd popped return
address**, which is the exception-boundary question R0371 investigated
and deliberately left open.

## 4. Two oracles disagreed, and the manual settled it

Masking broke MCL68 at instruction 2,002 — a regression from 1,611,724
that the R0369 ratchet caught immediately, exactly as designed.

MCL68 does `move #$275A,SR`, reads it back, and requires `$275A`. Bit 6
of `$275A` is reserved. Our model returns `$271A`.

**MCL68 is wrong, and its own upstream says so.**
MicroCoreLabs/Projects issue #6, *"M68k - wrong MOVE from SR test"*,
reported by Stovent in 2021 and still open, names this exact test, says
it should expect **`$271A`**, and reports confirming it on **real 68000
hardware** — a Philips CD-i.

So the model produces the value real hardware produces, the value the
Authorized source requires, and the value the corpus reports on 22,500
cases. Eight MCL68 checks are quarantined under R0370's S-6, all eight
being the MOVE-from-SR form, each carrying that citation.

This is the quarantine mechanism earning its place: without it, one
known-defective test in a vendored binary would have blocked a fix that
the manual, the hardware and a second emulator all agree on.

## 5. One §24.2 redefinition, named

`test_move_ccr_ai_does_not_misdecode_dn_shape`
(`tests/machine/test_cpu_move_ccr.c`) asserted that a CCR write of `$FF`
reads back as `$FF`. It now asserts `$1F`. The test's own purpose —
that the Dn-shaped opcode is not misdecoded as the (An) form — is
unchanged and still tested: `$1F` could only have come from D3, because
the memory the AI form would have read holds zero.

## 6. Verification

- `cmake --build build --target verify` — **25,437 PASS, zero FAIL.**
- Release configuration clean, zero warnings.
- MCL68 back to `ALL_DONE` at 1,611,724 instructions; the frontier held.
- Four new host tests, including one that reproduces the exact value
  from the upstream hardware report.
