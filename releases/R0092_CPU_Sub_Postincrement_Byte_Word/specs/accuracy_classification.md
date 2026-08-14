# Accuracy Classification — R0092

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for both decoded forms
  (`SUB.B (An)+,Dn`, `SUB.W (An)+,Dn`), including the A7 byte-size
  postincrement exception.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
