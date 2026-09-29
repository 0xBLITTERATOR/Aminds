# R0480 — The card is written when the guest writes, not on a timer

**Release Document written by R0502 on 2026-09-29** — the release was opened,
implemented and validated on 2026-09-21 with a Gate 0 record
(`docs/research_gate0.md`), a specification folder, a host test
(`tests/host/test_writeback_span.c`) and register rows, but **no Release
Document was ever written** — the Frozen Reference disposition sweep found
the folder without one. This document reconstructs the release from those
artefacts and from the repository's history; every statement below has a
named source. Nothing about the release's behaviour is decided here.

## What it did, and why

Francesco's instruction of 2026-09-21, recorded at the head of
`docs/research_gate0.md`: *"vorrei qualcosa di più trasparente all'utente,
deve essere come una vera Amiga"* — rejecting the flush hotkey and the dirty
indicator proposed the same day. Before this release the card was written
only after a 65-second hole and only at the second consecutive quiet
five-second status; a long write burst never reached the card at all, and
powering off lost whatever had not (Gate 0 §1). On an A500 the medium *is*
the persistent thing; here the card is the only persistence.

**The decision is ADR-0059 Amendment A2** (`docs/adr/0059-sd-storage-path.md`
:1293, *"the card is touched when the guest's data needs it, not on a
schedule"*), drafted out of this release and R0479, **RATIFIED by Francesco
on 2026-09-21**. Implementation: commit `82d83ebf`, *"R0480: the card is
written when the guest writes, not on a timer"* — `src/hal/rpi4/main.c`
(the `wt_*` status counters are its instrument).

## Gates, as they happened

- **Gate 0** — `docs/research_gate0.md` (2026-09-21).
- **Gate 1** — `specs/`.
- **Gate 2** — the amendment's own review, in ADR-0059 A2.
- **Gate 3** — commit `82d83ebf`; host test `tests/host/test_writeback_span.c`
  (moved into this folder by `da3ac32d`, the rule that every release's tests
  live in its own directory).
- **Gate 4** — **on the board, 2026-09-21, by Francesco** (Platform Input
  register, *"A2-W2 DISCHARGED 2026-09-21 — WRITE-THROUGH WORKS ON THE
  BOARD"*): *"Ok il file è persistente ma la ratio non è fissa a 100"* — **the
  file survived a power cycle**, the release's whole purpose; the mechanism
  exact and minimal: `storage: written stop=35385us bytes=512 fsync=0 …
  runs=2` — one sector, not the image. Its first board run had hit A2
  decision 5's own guards (`refused not-due`), repaired before this reading.
- **The cost, disclosed at Gate 4:** ≈ 35 ms per commit, **ten times the
  estimate** — the estimate was wrong by an order of magnitude and the error
  is recorded in the register. **R0482** (*a disk commit is one block
  write*) was opened from this finding and met benchmark 2 on 2026-09-22.

## Gate 5 — FROZEN 2026-09-29 *(by R0502, on the evidence above)*

§32.1 functional: the guest's writes reach the card when the guest writes
them, and persist across a power cycle — met on the board. §32.2 technical:
the amendment ratified, the mechanism in the HAL entry point where the
storage stop already lived. §32.3 validation: host test in this folder;
bare-metal 2026-09-21 as above. §32.4 documentation: this document, the
Gate 0 record, ADR-0059 A2; known limitation — the per-commit cost, taken up
and reduced by R0482. Register rows: none of its own remain open; the
persistence requirement (*"la persistenza è un requisito non negoziabile"*,
2026-09-12) is met.
