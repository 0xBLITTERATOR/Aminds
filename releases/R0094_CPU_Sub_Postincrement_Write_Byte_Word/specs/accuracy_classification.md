# Accuracy Classification — R0094

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for both decoded forms
  (`SUB.B Dn,(An)+`, `SUB.W Dn,(An)+`), including the A7 byte-size
  postincrement exception applied to the write direction.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
