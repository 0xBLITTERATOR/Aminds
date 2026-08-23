# R0344 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6) for 62 of 68 rows
(`EXACT`); the remaining 6 are Class M tabulated maxima (`MAXIMUM`).**

- **The six `MAXIMUM` rows** are the Long register forms of BCHG, BCLR
  and BSET, both dynamic and static. ADR-0014 Decision 5 names them
  ("the starred Table 8-8 long forms") and assigns them to Class M.
  Only `n` is a maximum: the published `r`/`w` are exact and were
  measured against the real bus.
- **BTST's Long forms are `EXACT`, not `MAXIMUM`.** They carry no
  asterisk in the printed table, and the reason is physical: BTST never
  writes its destination, so its cost cannot depend on the bit's prior
  value. This distinction is asserted by test.
- **The 60 Byte memory rows are `EXACT`**, composed from the printed
  bases and Table 8-1's Byte column, double-entry verified.
- Real bus access matches the published `r`/`w` at **all 68 forms** —
  no shortfall, no surplus, no Class P entry, no addition to the
  exception list.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Table 8-8 is now closed.**
