# R0493 — Gate 2 blind review of the parallelism candidates

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied; every repair grepped for in
the analysis, the release document and the state file before the next
attempt (DTP-9). The brief tells the reviewer R0454 is FROZEN and MERGED.

## Attempt 1 — verdict FAIL (on revision 1; 6 blocking, 9 conditions, 7 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "823 ms per 1,000 frames" — the host window is 250 frames; the per-blit figure was 4× too small (0.96 → 3.9 µs host, 5 → 20 µs board) | R0485 `:302`; R0484 `:38`; the evaluation `:12–13` | recomputed throughout; the margin argument rebuilt |
| B-2 | "A/B/C/D slots" and a 100–250 µs blit — the heavy blits write A and D only (`:319`); 28.7 steps × 13.32 CCK = 382 clocks ≈ 108 µs; the first read ≈ 11 µs in | R0490 `:319`, `:610`; R0487 `:242` | corrected; the surviving argument is partial materialisation (the first read needs BZERO only) |
| B-3 | the item-2 counterexample assumed 3,255 re-hand-offs a frame; the measured minimum distance 2,897 > a 382-clock blit puts every such write before the run is armed; the rate INTO a pending range is unrecorded | R0490 `:504`, `:1013–1015` | restated as an unmade measurement for H |
| B-4 | the presentation worker classed C on "would read them where they are" — ADR-0037 C3 borrows the Representation for one line (64 µs) and names the queue/copy discipline a Platform Output ADR's; that is §15's D; F had it as conditional | `0037:491–498`; `am_chipset.h:2853–2859`; R0492 §2.4 | reclassed D; the slack corrected to 64 µs for the draw; the queue in the cost model |
| B-5 | R0490 `:1006–1007` cited for the fill's inlining — it is `:1009–1011` | R0490 | corrected in the analysis and the release document |
| B-6 | audio's 1.3 points tagged [M] — R0490 says "I for the split" | R0490 `:756`, `:790–791` | [I], an upper bound |

### Conditions, all applied

C-1 the D-word landing stays on Core 0 — subtracted from the useful work
[E for the split]. C-2 ADR-0048's R0440 regression (+fb 115 vs 117/118)
cited as the presentation candidate's strongest counterexample and its
cache/memory term. C-3 "six and four orders of magnitude" struck. C-4 the
per-sample figure recomputed (≤ 0.039 µs host); the E verdict rests on the
total mass. C-5 the L1 residency's transfer tagged [I]. C-6 the
Representation's size (`units` × 4 bytes ≈ 3.6 KB), not the framebuffer
row. C-7 the worst case stated beside the expected case. C-8 Sec. 10
dispositioned (satisfied in kind; the grain the ADR's to confirm). C-9 the
governor's deadline stays on Core 0; the movable part of the 12 stated as
less than 12.

### Minor, all applied

M-1 26.8 % is the stolen-slot bound; the grant cadence one per 6.11. M-2
E5 is R0485's. M-3 "one Class D" → two (Denise beyond the line the third,
not recommended). M-4 T3's 310 / 305 by phase. M-5 the 106 named. M-6
R0490 does not establish exactness under every blit shape. M-7 E4's kinds.

Revision 2 committed for attempt 2.
