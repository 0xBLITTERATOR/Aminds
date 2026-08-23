# R0349 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6). 63 rows `EXACT`,
1 row `CONVENTION` (X-C5), 1 row published centrally (ILLEGAL). 28 rows
additionally carry a Class P exception-list entry.**

- **X-C5 (RTR)** publishes `20(5/0)` as a numbered convention, settling
  the last cell R0326 Sec 8.3 quarantined. Unlike MOVEM's two, this one
  was flagged on semantic grounds and is confirmed directly by the
  handler's own read count (4 word-equivalents). The page image was not
  obtained; Sec 8.3's alternative route was taken and the limitation is
  stated.
- **X-P13** (21 forms): MOVE to SR at every mode, the six
  ANDI/EORI/ORI-to-CCR/SR forms, and RTS/RTE/RTR — one read fewer than
  documented, cause S-1's fetch-ahead.
- **X-P14 / S-4** (7 forms): MOVE from SR to memory writes without the
  documented destination read. Cause is **not** S-1 but an inconsistency
  with `handle_clr_*`, which does perform that read. Registered
  separately with its own helper so the record carries the true cause.
- **36 forms match exactly**, including MOVE to CCR at all 12 of its
  addressing modes — the contrast that explains the printed MOVE to
  CCR / MOVE to SR asymmetry as behavioural rather than typographic.
- **ILLEGAL** publishes Table 8-14's Illegal Instruction entry
  `34(4/3)` through the central publisher; its −1 read is X-P2's
  phenomenon on the same code path, asserted as such rather than
  renumbered.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- **Table 8-12 is now closed, and R0326 Sec 8.3's quarantine list is
  fully discharged** — no cell in the campaign remains withheld.
