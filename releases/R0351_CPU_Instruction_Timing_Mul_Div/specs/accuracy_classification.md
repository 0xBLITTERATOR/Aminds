# R0351 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6). 22 rows `EXACT`
by documented formula; 21 rows `MAXIMUM` (Class M).**

- **MULU/MULS (22 rows) publish `EXACT`.** ADR-0014 Decision 5 reserved
  this choice for their batch, and the source prints the formula in
  full, so Manifest Sec 7.3's Historical Fidelity priority applies
  without any Sec 6.4 obstacle. `n` is computed per execution from the
  real source operand.
- **DIVU/DIVS (21 rows) publish `MAXIMUM`.** No formula is documented
  for them — only a claim of "less than 10% difference between the
  best- and worst-case timings" — so their starred cells remain
  tabulated maxima. Charging a maximum is ADR-0013 Decision 3(c)'s
  recorded convention.
- Both MUL formulas reach exactly the printed starred maximum of 70 at
  their own documented worst case, from two different counting rules.
  That reconciliation is asserted, not assumed.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- **The data rollout is complete: 1164 of 1164 dispatch rows publish,
  and no row reads `UNAVAILABLE`.** R0326 Sec 8.3's quarantine list was
  fully discharged at R0349.

## Campaign-wide disclosure summary

| Class | Entries |
|---|---|
| **C** — numbered conventions | X-C1 STOP, X-C2 Address Error, X-C3/X-C4 MOVEM, X-C5 RTR |
| **M** — tabulated maxima | DIVS/DIVU (here), Table 8-8's starred long forms (R0344) |
| **P** — documented ≠ real | X-P1…X-P14 |
| **S** — disclosed simplifications | S-1 fetch-ahead, S-2 TAS bus lock, S-3 MOVEM extra word, S-4 MOVE from SR missing read |
