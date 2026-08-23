# R0353 — Accuracy Classification

- **X-C7 (new numbered convention):** autovectored interrupt entry
  publishes and charges Table 8-14's `44(5/3)` as printed, kind
  `CONVENTION` — the footnote's four-clock acknowledge assumption
  disclosed; the Amiga's real VPA/E-clock acknowledge is H-6, open,
  deferred to the milestone that must model the E clock anyway (CIA
  accesses). Event-accurate entry duration, per ADR-0013 Decision 3's
  classification, unchanged.
- **Clause (i)/(ii) placement** is boundary-event placement:
  cycle-accurate per the same classification.
- The stopped state reproduces the documented STOP semantics (US
  Manual Sec 6): halt until an acknowledged interrupt; each halted
  step is one CCK of machine time.
- Level-7 edge sensitivity (NMI) vs level-sensitivity of 1–6: per the
  US Manual's own distinction; the held-7 non-retrigger is asserted.
- No new hypothesis; H-6/H-7 unchanged and open; S-1..S-4 unchanged.
