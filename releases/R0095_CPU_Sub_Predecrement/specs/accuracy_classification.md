# Accuracy Classification — R0095

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`SUB.L -(An),Dn`). Result value, address-register decrement
  ordering, CCR semantics, and `pc` advancement match real MC68000
  behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
