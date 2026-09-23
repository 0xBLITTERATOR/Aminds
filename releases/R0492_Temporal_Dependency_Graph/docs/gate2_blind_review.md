# R0492 — Gate 2 blind review of the unified temporal dependency graph

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied; every repair grepped for in
the analysis, the release document and the state file before the next
attempt (DTP-9). The brief tells the reviewer R0454 is FROZEN and MERGED.

## Attempt 1 — verdict FAIL (on revision 1; 7 blocking, 10 conditions, 5 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the CPU write/read distances reversed: R0487 gives the write 1 (read at the next clock's stage) and the read 0 (the value as of the grant clock's tick) | R0487 `:214`, `:216`; R0485 `:186` | both rows corrected |
| B-2 | §2.5 "historical without exception" flattened R0490's own notes — the register file's one-structure rendering is architectural (`:907–909`), the sprites'/bitplane's "nothing worth it" execution (`:452`, `:409`) | R0490 | §0 and §2.5 state the mixed classification; the state row mirrored |
| B-3 | §5 said the bring-up stages have no edge into the machine; B9 writes COLOR00 and advances the clock | R0491 B9 | B9 named as the one platform node with an inward edge |
| B-4 | the disk and the serial port — Class B in R0490 §5 — appeared in no deferrable row and were swept into §2.5 | R0490 `:780–784`, `:806–816`, `:827–841`, `:1001–1003` | §2.2 rows added with R0490's own declines; §1.3's invalidation points extended |
| B-5 | "registers at BLTSIZE" — R0490 corrected exactly that at its own attempt 1 (live registers, read at every word) | R0490 `:465–466`, `:474–475`, `:704–706` | §3 row 2 corrected |
| B-6 | three pointers a line off (`R0487:460` is the TAS row; `R0485:184` a table separator; `R0485:236` the skip row) | the files | `:461`, `:186`, `:154`/`:187` |
| B-7 | F-D1 quoted without "between the blitter and the display"; the CPU-side coupling is 2,897 at the minimum | R0490 `:916–918`, `:504` | scope restored in §0 and §2.3 |

### Conditions, all applied

C-1 B6's health mailbox round-trip added to the synchronisation points.
C-2 "in every case but one" → two (the CPU's internal time; B9). C-3
"exactly three" deferrable edges → three with sparse observers, three
coarser, two declined on mass. C-4 the register file's writers: sprite DMA
and audio DMA added (R0490 `:890–891`, `:898–900`). C-5 the CIA row carries
R0490's untested advance-by-count sketch and its decline. C-6 §4's closing
reconciled with §6's hand-over and tagged [I]. C-7 R0485 §4's table cited
to `:197`; B5/B6/B9 attributed to its rows `:195–197`. C-8 the Reads line
and the release document's list aligned on the execution document's
sections and R0491's. C-9 R0490 ends at `:1025`. C-10 the disk row's three
distances.

### Minor, all applied

M-1 the CPU column's rows 6, 7, 9 restored to R0487's full wording. M-2
the PL011 removed from "agents beyond Core 0". M-3 the flush-set ranges
`:574–695`, `:759–770`. M-4 DTP-8's owner item recorded as discharged. M-5
§3's classes stated; audio's row 10 tagged [I].

Revision 2 committed for attempt 2.
