# R0314 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310/R0311/R0312/R0313 applies unchanged.
- **Scoped to exactly 70 handlers** (ADDI/SUBI/ANDI/ORI/EORI's own
  entire memory-form family). Roughly 548 word/long data-access call
  sites remain unchecked after this Release - a disclosed, tracked,
  in-progress rollout campaign.
- **The two-extension-word DI/IX shape is correctly modeled**: real
  MC68000 hardware's own bus interface unit would likewise only fault
  on the actual destination access cycle, not on reading the
  immediate value or the ea displacement (both legitimate, always-
  aligned fetch-stream reads) - confirmed by a dedicated test.
- Byte-sized `.B` accesses correctly have no alignment constraint,
  matching real hardware.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
