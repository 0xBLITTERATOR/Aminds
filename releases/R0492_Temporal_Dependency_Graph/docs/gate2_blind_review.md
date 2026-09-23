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
| B-7 | F-D1 quoted without "between the blitter and the display"; the CPU-side coupling is 2,897 at the minimum | R0490 `:916–918`, `:504` | scope restored in §0 — and NOT in §2.3, as attempt 2 B-1 found: a mirror recorded as done without the grep |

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

## Attempt 2 — verdict FAIL (on revision 2; 2 blocking, 4 conditions, 10 minor; attempt-1 repairs confirmed except B-7's §2.3 mirror)

### Blocking, both confirmed and applied in revision 3

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §2.3 still quoted F-D1 without "to the display" — the attempt-1 B-7 repair reached §0 only, though the log said "§0 and §2.3" | R0490 `:917–918`, `:504` | §2.3, the §2.1 beam-race row and §3 row 13 all scoped; the log entry corrected |
| B-2 | the HAL's ADF load named as a writer of chip RAM — it writes the medium (`g_disk_medium`) | `main.c:1274`, `:1621`; R0491 B7 | removed; the HAL's only chip-RAM writes are the synthetic guest-image loads before a guest runs (`guest.c:139/365/480`) |

### Conditions, all applied

C-1 §2.3's "None established" scoped to machine edges; the presentation
work named as the one Class C form. C-2 the IPL's two derivation points
and the DSKSYN caller (R0490 `:869–873`). C-3 Denise's five flush sites
(R0485 `:163–165`), the landing-log overflow in §2.2's row. C-4 R0485
§4's instruments-only row set aside explicitly.

### Minor, all applied

M-1 "nothing worth it" cited to R0490's class definition `:366–367`. M-2
the count: three notes. M-3 the flush-set ranges in §2.2. M-4 the release
document's `:181–194` → `:181–197`. M-5 the 2.26 µs cited to `:728–729`.
M-6 "removes CPU-internal work". M-7 "the pointers" dropped. M-8 §3 row 2's
CPU cell restored to R0487's row 2 ("open set"). M-9 the SD card as a
polled device with no DMA. M-10 P1/P3 attributed correctly.

Revision 3 committed for attempt 3.

## Attempt 3 — verdict FAIL (on revision 3; 1 blocking, 4 conditions, 6 minor; attempt-2 repairs confirmed in the analysis and its mirrors)

### Blocking, confirmed and applied in revision 4

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §0 gave all four conditional edges the SMP boundary and "the machine-side three" the compute-or-adopt shape; Denise's is conditional on a new Display Representation, Aminds-architectural (§2.4 and the state row had it right) | R0491 `:384–390`; §2.4 | §0 states the four separately |

### Conditions, all applied

C-1 the blitter's slot stream (Class A, R0490 `:551–554`) added as a
§2.1 row and named in §2.5. C-2 the R0438 stage's chip-RAM writes
(`main.c:2859–2860`, `:2868–2869`) and Copper/Paula arming added to the
chip-RAM writers and to B9's row; `guest.c:600`. C-3 environments on the
[M] tags (board / host). C-4 the Copper's BBUSY half is one clock (BFD,
R0490 `:495`, `:520`).

### Minor, all applied

M-1 "taken because it is convenient" restored. M-2 226 CCK (R0486 `:217`).
M-3 the CPU's memory write given its own row and rationale (R0487 `:217`).
M-4 the disk decline quoted verbatim. M-5 the SD card out of the agents
list. M-6 §5 points at §1.3's publication points.

Revision 4 committed for attempt 4.

## Attempt 4 — verdict FAIL (on revision 4; 2 blocking, 2 conditions, 4 minor; attempt-3 repairs confirmed in the analysis and its mirrors)

### Blocking, both confirmed and applied in revision 5

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §5's "B9, the single platform node with an edge INTO a machine participant" — B3 carries the seams, /KBRST's reset and DSKCHANGE inward while a guest runs (the document's own §1.1, §1.3, §2.2 say so); an overcorrection of attempt 1 B-3 | R0491 `:205`, `:232–239`, §3.1 | two inward nodes stated |
| B-2 | the grant row's writers "stage a, h–l" and readers "every DMA engine" — R0485 §3: stages d, e claim too, k does not; `dma_slot_taken`'s only reader is `blt_tick`, `bpl_claimed` is read by the Copper and sprites | R0485 `:142–153` | row rewritten from the table |

### Conditions, both applied

C-1 R0490 supplied the brief's matrix fields (§3), not §9's answers;
§3's column sources named. C-2 §5's "all" — B5/B6's read-only
observations added as the third kind.

### Minor, all applied

M-1 R0485 E3 `:512–514` for "outside the shipped image". M-2 T3
`:205–218`. M-3 temporal ordering named in §1's intro. M-4 R0487 row 12
attributed to the CPU; DMA-side atomicity to R0485 §3 / R0490 §3.11.

Revision 5 committed for attempt 5.

## Attempt 5 — verdict FAIL (on revision 5; 1 blocking, 4 conditions, 7 minor; attempt-4 repairs confirmed in the analysis and its mirrors)

### Blocking, confirmed and applied in revision 6

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | `:367–368` cited for eleven matrix fields; the range carries "owner" only, the rest run to `:375` — a pointer introduced by the attempt-4 C-1 repair | R0490 `:367–375` | `:367–375` in the analysis and the release document |

### Conditions, all applied

C-1 §0's "in every case but two" scoped to all of §2.1's rows. C-2 §3's
derivation sentence scoped to the blitter's and audio's columns, rows
1–9 and 13. C-3 `cop_claimed`, `blt_claimed` added to the grant's state
cell. C-4 the header's failure history re-sequenced by revision.

### Minor, all applied

M-1 "abbreviated", not "verbatim". M-2 2,897 is the demo's minimum
(4-plane; 1,224 on KS boot). M-3 the HAL split out as a chip-RAM writer;
the image loads no longer tagged B9. M-4 [M, host] on the beam-race row
and §3's caption. M-5 §2.2's header admits the cost verdicts. M-6 R0485
`:185–186`. M-7 "Class C form" reconciled with 2.4's conditional class.

Revision 6 committed for attempt 6.

## Attempt 6 — verdict PASS WITH CONDITIONS (on revision 6; nothing blocking; 2 conditions, 6 minor; all attempt-5 repairs confirmed in every mirror)

| id | finding | verified against | repair (revision 7) |
|---|---|---|---|
| C-1 | "three of R0490's notes class a rendering otherwise" — the interrupts' two derivation points are a fourth (architectural) | R0490 `:880–881` | four, in §0, §2.5, §6 and the state row |
| C-2 | §2.4's Denise row carried only the representation condition; any cross-core form also meets the one-core platform and the unmeasured join | §2.3, §0 | the row's boundary and limiting factor extended |
| M-1 | "one line wide" → two | review log `:129` | corrected in the header and the release document |
| M-2 | the R0438 stage's DMACON enable is at `main.c:2881–2883`, outside the cited range | `main.c:2881–2883` | range widened |
| M-3 | the CIAs are also declined on mass (R0490 `:861`) — three, not two | R0490 `:861` | §0 and the state row |
| M-4 | audio's row-14 cell lacked the reset carve-out | R0491 §3.3 | added |
| M-5 | §0's figures carried no class/environment | DTP-1 | one [M, host] on the paragraph |
| M-6 | the CPU's row-14 cell gave R0487's answer where the preamble promised R0491's | R0491 §3.4 | both given |

Revision 7 is the frozen text. Six attempts; five FAIL; the sixth PASS
WITH CONDITIONS, applied.
