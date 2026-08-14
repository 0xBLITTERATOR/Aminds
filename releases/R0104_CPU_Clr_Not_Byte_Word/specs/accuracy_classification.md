# Accuracy Classification — R0104

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for all four decoded forms
  (`CLR.B`/`CLR.W`/`NOT.B`/`NOT.W`, register-direct). Result value,
  upper-bits preservation, CCR semantics, and `pc` advancement match
  real MC68000 behavior.
- **Address-error accurate:** N/A — no Memory access at all.
- **Bus-width accurate:** N/A — register-direct only.
