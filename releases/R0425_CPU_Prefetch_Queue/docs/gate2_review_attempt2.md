# Gate 2 — Architecture Review (attempt 2) — R0425 / ADR-0035

**Reviewer:** Opus 4.8 (`gate-architecture-review`), blind/independent.
**Date:** 2026-09-02. **Verdict: FAIL — narrow.** Thesis re-endorsed;
B2/B3/M1/M2/m1/m2/m4 verified resolved against the manual and code. Two
blockers remained, both ledger/citation (no re-architecture); C3–C5
minor.

## Blockers (fixed 2026-09-02, this remediation)

- **C1 — the DS-3/DS-4 discharge claim was self-contradictory, and the
  sweep had not reached the campaign register.** The ADR both
  "discharged DS-3/DS-4" and excluded X-P12/X-P14 — but the campaign
  register defines DS-3 = X-P12 (S-3) and DS-4 = X-P14 (S-4), so they
  are the same items. The exclusion is correct (R0347 §5: MOVEM's extra
  word is transfer-loop, not prefetch; R0349 §7 + R0379: X-P14 is a
  handler inconsistency, already repaired). → *Fixed:* removed the
  discharge claim from all three R0425 artifacts; corrected the stale
  rows the sweep should have caught — `CORRECTNESS_CAMPAIGN_STATE.md`
  DS-3/DS-4 rows and the "Class P … whole class discharges with DS-1"
  over-claim (false for X-P7/X-P12/X-P14), and `CUSTOM_CHIPSET_
  MILESTONE_STATE.md` lines 359 and 804.
- **C2 — Decision 1 mis-sourced the central state (§6.4 regression from
  m3).** It cited `um.txt:757` (an MC68010 loop-mode passage) as
  authority for the plain-68000 IR/IRC/IRD, contradicting the ADR's own
  F2/Ground-truth (the names come from the secondary decapped-silicon
  source). → *Fixed:* Decision 1 re-attributes the naming to the
  secondary source (F5) and frames `um.txt:757` as 68010 structural
  corroboration only.

## Minor (fixed)

- **C3** Decision 8 now states X-P6 reaches (3/7) (handler-prefetch −1
  recovered; aborted-fetch −1 + X-C2 remain), not (2/7)/(4/7).
- **C4** the Gate 0 exclusion line now cites R0340 §7 / R0347 §5 /
  R0349 §7 + R0379.
- **C5** the state-file R0425 family list (line 804) brought to the
  corrected family.

## Task-specific confirmations (from the reviewer, recorded)

ANDI/ORI/EORI-to-CCR-vs-SR handling coherent (Table 8-12: to-CCR and
to-SR both 20(3/0); MOVE-to-CCR 12(1/0) ≠ MOVE-to-SR 12(2/0) proves CCR
writes alone don't refill; the 3 imm-to-CCR forms correctly deferred to
Gate 3; X-P13 balances to 21). RTR dual status correct. Reset-fill 6
reads = Table 8-14 RESET 40(6/0), discharges X-P15. BRA/Bcc scoping
correct (X-P1 = Bcc.B only). The three Gate-3 deferrals are legitimate
sourcing/implementation items, not hidden decisions — Gate 3 can
proceed once C1 is fixed.

## Disposition

All conditions applied. A focused Gate 2 re-verification (attempt 3)
confirms C1/C2 before ratification (the reviewer asked for a confirming
look on those two, as both touch the ledger and §6.4).
