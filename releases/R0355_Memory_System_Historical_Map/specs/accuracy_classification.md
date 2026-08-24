# R0355 — Accuracy Classification

- The window decode and storage are **transcription** (F-M1, the ADR's
  normative table, each row source-cited).
- H-M1/H-M3/H-M5 are **conventions**, disclosed at every published
  surface (doc comments + this release's docs): unmapped/device reads
  $0000 and writes ignored; ROM writes ignored on the timed path.
- 24-bit masking and the $FFFFFE wrap are **transcription-level**
  consequences of F-M5 (the physical bus width); per-cycle independent
  resolution is U1's requirement.
- Timing: INTERIM — every window ARBITRATED until R0356 (disclosed);
  the accuracy classification of timing itself is unchanged from
  ADR-0013/0015.
- The fault-injection harness is test-infrastructure (§15.7): no
  accuracy claim attaches to it; its obligation is semantic
  preservation of the 421 migrated tests.
