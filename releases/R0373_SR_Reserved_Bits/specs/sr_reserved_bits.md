# Specification — Status Register Width

## S-1 — What exists

The status register implements **T (15), S (13), I2-I0 (10-8), and
X N Z V C (4-0)** — mask `$A71F`. The condition code register is its low
five bits — mask `$001F`.

Bits 5, 6, 7, 11, 12 and 14 are reserved (MC68000 User's Manual,
Section 2) and are **not storage**: they read as zero however they are
written (M68000 Reference Manual, MOVE from SR: "Unimplemented bits are
read as zeros").

## S-2 — Where the masks apply (normative)

Every write of the status register **from data** applies the appropriate
mask:

- full-SR writes — RTE, STOP, MOVE to SR, ANDI/ORI/EORI to SR — mask
  with `AM_CPU_SR_IMPLEMENTED`;
- CCR-only writes — RTR, MOVE to CCR, ANDI/ORI/EORI to CCR — mask the
  low byte with `AM_CPU_CCR_IMPLEMENTED`.

Writes that set or clear individual named flags need no mask, because
they cannot name a bit that does not exist.

**Any new instruction that writes the status register from data is
covered by this rule**, and the two constants exist so that it cannot be
met by copying a literal `0x00FF` from a neighbouring handler.

## S-3 — MCL68's MOVE-from-SR checks are quarantined

Eight checks in the vendored MCL68 suite require reserved bits to be
retained. They are quarantined with the citation, under R0370's S-6.

The justification is unusually strong and is recorded so it is not
re-litigated: it is a **known open defect in the suite itself**
(MicroCoreLabs/Projects issue #6, 2021), which names the same test,
gives the same corrected value this model produces, and reports
confirming it on real 68000 hardware.

Should upstream ever fix the suite, these eight entries must be removed
in the same release that updates the vendored binary — a quarantine
entry that no longer fires is an accusation with nothing behind it.
