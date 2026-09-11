# R0458 — Francesco's FS-UAE observation (2026-09-11)

**The report, verbatim:** "Confermo ho appena fatto il test su FSUAE e la
rom che sta avviando Aminds è proprio come descrivi tu." In English: he
had just run the test on FS-UAE, and the ROM Aminds is booting behaves
exactly as described.

**What was described to him:** the sequence ADR-0027 Amendment A1
predicts, grey → lighter grey → white → the hand after about 4–5 s, with
no other colour. That is the research record's §4.3 (`$444` → `$888` →
white → the hand at f212, 4.24 s).

**Where it sits:**
- **What it corroborates.** An independent run of the same Kickstart 1.3
  ROM, on a reference emulator, shows the whole pre-hand sequence A1
  predicts, not only the Copper's behaviour at the illegal MOVE. It also
  shows no green frame and no bands.
- **What it is not: independent hardware evidence.** FS-UAE is built on
  WinUAE's emulation core, and WinUAE is already one of A1.2's secondary
  sources (`custom.cpp`, `test_copper_dangerous`). The observation
  confirms that source end to end. It does not add a new source. Its
  grade is **hypothesis grade** (an emulator), recorded with that
  reliability.
- **H-1's status is unchanged:** a convention on convergent secondary
  evidence, with a hardware trigger (a Copper bus trace of a MOVE to a
  protected register on an OCS A500).
- **A1.6(3) remains open and optional:** Francesco's recollection of a
  real A500 boot.

**Disposition:** cited in A1.2's secondary list when Gate 2's findings are
applied. The blind review already running is not interrupted.

*(2026-09-11, Gate 2 attempt 2, n-10: the FS-UAE version was not recorded. The run corroborates the gross outcome of a WinUAE-derived core, not the pinned WinUAE revisions.)*
