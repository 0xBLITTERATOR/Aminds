# R0417 — Serial UART

**Status:** FROZEN — **Date:** 2026-08-28 — **New ADR:**
ADR-0032 (Proposed) — Gate 2 via `gate-architecture-review`;
Gate 3 escalation per rule 13 (bit-serial timing, a new engine
class).

## Scope

Paula's UART: SERDAT/SERDATR/SERPER, bit-level TX/RX at N+1-CCK
timing, TBE/RBF/OVRUN via the backbone, UARTBRK's owner, the
RXD/TXD seam (test-injection now, host bridge later — a seam, not
a contract), and the DiagROM instrument (R0415's adoption: the
chipset's first external oracle, tools-side, never in verify). NO
DMA, no slots, no arbiter surface.

## Gate history

- **Gate 0 (2026-08-28):** record under the protocol with the
  corrected tools — 65-node union, F-SR1…F-SR6, SRC-8.
- **Gate 1 (2026-08-28):** ADR-0032 + design.
- **Gate 2, attempt 1 (2026-08-28): FAIL** — four blockers: B-1
  SERDATR bit 8 inverted between sources (SRC-9; App A contradicts
  its own transmit diagram); B-2 the TSRE paraphrase corrupted the
  $00 byte (the source names a POSITION: == $0001, check-before);
  B-3 the reset postures (RXD idles MARK; TSRE reads 1 at reset — grounded on
  node003D/node01A3 (B-17's later correction: DiagROM's actual
  poll is TBE, bit 13)); B-4 the state table closed at
  ELEVEN (the edge-detector's memory added, the meaningless
  ser_tx_started deleted). M-5…M-9 and m-10…m-14 applied. Report
  archived. **The reviewer's TX-only re-scope option DECLINED by
  the orchestrating session, on the record:** the state file's
  "TX first" was sequencing for the DiagROM unlock (delivered at
  freeze either way); splitting SERDATR's mixed TX/RX register
  across two releases costs more stored-not-consumed rows than
  the fully-specified repairs; Francesco may override at
  ratification. **Completed per attempt 2's M-21 — what was
  declined and the evidence both ways:** the reviewer's ground was
  that B-1, M-5, M-6 and most of B-4 were RX-ONLY, making TX-only
  the near-source-clean path; the strongest evidence FOR keeping
  RX (found by the same reviewer): DiagROM's own
  `realLoopbackTest` (initcode.c:206-260) writes SERDAT and WAITS
  ON RBF — a TX-only R0417 could not run the instrument's own
  loopback test.
- **Gate 2, attempt 2 (2026-08-28, scoped): FAIL** — B-15 the
  research record NEVER OPENED in rev 2 (git-proven; SRC-9's
  record half, SRC-8's resolution and the alias sweep all
  unlanded there); B-16 the design's three retired "only-the-
  final-1" copies; B-17 the DiagROM justification naming the
  WRONG BIT (DiagROM polls TBE bit 13, never TSRE — and the
  corrected claim is DECISIVE corroboration for SRC-8: under the
  losing reading DumpSerial would latch its own serial off after
  40 timeouts). M-18 (the "idle" double-binding — one reading
  deadlocked TX), M-19 (CC-29), M-20, M-21, m-22…m-27. All
  applied as rev 3. Report archived
  (`docs/gate2_review_attempt2.md`).
- **Gate 2, attempt 3 (2026-08-28, scoped): PASS WITH
  CONDITIONS** — 24 of 25 repairs verified landed (the record
  git-proven opened; the DiagROM correction re-derived exact
  against earlystart.s/initcode.c/amiga.c; zero retired-phrase
  survivors under flattened sweep); the 25th was this document's
  own gate-history bullet (B-28, the fourth one-copy-short —
  fixed), plus the revision labels (M-29/M-30) and four
  one-liners (m-31…m-34), all applied with the flattened sweep
  PASTED per the reviewer's process condition. Report archived
  (`docs/gate2_review_attempt3.md`). ADR-0032: **Accepted subject
  to ratification** pending the condition-pass verification
  below.

- **Gate 3 (2026-08-28, Opus via `gate-new-mechanism-implementation`):**
  implemented per S-1…S-7, no unimplementable lines. The four TX
  anchors measured from the pin, all exact; a FALSE GREEN caught
  in the suite's own authoring (the PAL/NTSC trace aliasing —
  recorded in code); the harness's decoder bug caught by the
  synthetic-ROM run and fixed with its reasoning in place. Two
  declared additions beyond S-6's list: `tests/execution/
  am_diagrom_run.c` + its CMake target (a Python script cannot
  load a ROM into a C model — the am68k_host_run shape), and the
  driver samples TXD at instruction boundaries WITH a
  largest-gap guard that refuses to decode if sampling could miss
  a bit (D5's per-CCK contract asserted in the suite, which
  drives the clock directly). **THE INSTRUMENT PROVEN END TO END:
  a synthetic $FC0000 ROM using DiagROM's exact polling idiom
  (btst #5,$dff018) decoded 25/25 characters** — reset, OVL, ROM
  execution, the byte lane, SRC-8's TBE level and the whole
  transmitter exercised by guest code. **DiagROM itself REFUSES
  on the ratified map** (512 KB @ $F80000 vs ADR-0016's 256 KB @
  $FC0000) — an ADR-0016/Roadmap question, Francesco's, recorded
  (R0415's record had the fact and never reconciled it).
  Tooling findings recorded: check_no_dynamic_allocation is
  comment-blind (trigger rowed); verify echo lines cannot carry
  apostrophes.
- **Gate 4 (2026-08-28, independent confirmation):** `verify`
  re-run: **27,136 PASS / 0 FAIL** (27,017 + 119); four
  discipline checks green; the perimeter exactly the eight
  in-scope files. The deviations adjudicated and ACCEPTED: the
  C driver addition (necessary, declared, not in verify); the
  instruction-boundary sampling with its checked gap guard; the
  const pin-read shape (the am_cia_port_a_pin precedent).
- **Gate 5 (2026-08-28): FROZEN.** ADR-0032 awaits Francesco's
  ratification; the DiagROM map question handed to him.
