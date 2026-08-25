# R0383 — Tests

**None added, none changed.**

The evidence is a two-step trace executed directly against the model and
reproduced in the release document: a JMP to an odd address, then the
fetch that faults. It shows the exception, the status word, the fault
address and the vector are all already correct.
