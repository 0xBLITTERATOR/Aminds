# R0462 — Gate 2 attempt 3 on ADR-0061: disposition of every finding

**The verdict.** Attempt 3 (`gate2_review_attempt3.md`, blind, Opus) returned
**FAIL** on ADR-0061 draft revision 4, with three blockers, eight conditions
and six minors. Revision 5 carries the repairs.

**What the session verified before accepting the findings:**

| finding | verified against |
|---|---|
| A3-B1 | WinUAE `disk.cpp:4665-4671` (pin `9fa67318…`): the write runs with `(selected \| disabled) == 15`. The session's own attempt-2 verification had stopped at `:4664`. A1's parallel attempt 4 found the same (its B-1) |
| A3-B2 | `0031:309` is decision 8, decision 9 starts at `:314` (deferral `:318-320`); `:117` is M-8 text, decision 2 starts at `:122` |
| A3-B3 | vAmiga `DiskController.cpp:283-286` (`drive ? … : 0`), `:383-406` (DSKBLK after moving the words); `Agnus.cpp:138` (`scheduleFirstDiskEvent()` at reset; sha256 `08e2d7b4…`); no "timeout" in R0462's `research_gate0.md` or `docs/sources/*` |
| A3-C3 | `tests/check_bus_discipline.sh:89-92`, `:127-131` (explicit participant lists) |
| A3-C5 | `0052:184-190` (*"an AVERAGE-headroom necessary condition"*) |

**Sequencing.** No file was edited while attempt 3 and A1's attempt 4 ran.

## Blocking

| id | disposition |
|---|---|
| **A3-B1** | **Repaired everywhere.** D4.2 records that WinUAE agrees in both branches, with a correction note; the Register row and Decision 3 drop the dissent. Also corrected: A1 revision 5 (A1.3, H-F5, A1.6, A1.7, A1.8), R0464's evidence §6, both earlier dispositions (correction notes), and the state file's R0462 row. |
| **A3-B2** | **Repaired.** `0031:314-320` and `0031:122`. |
| **A3-B3** | **Repaired.** D4.3 becomes interpretation **I-DM5** (hypothesis table, Register) with a hardware trigger; the unsourced trackdisk-timeout claim is deleted; both dissents are recorded (WinUAE random bits, vAmiga deterministic zero words that complete a non-sync read); alternative (M), zero words, is argued (a second controller read clock for an unsourced behaviour, §6.5). A1 item 4's matching sentence is replaced. |

## Conditions

| id | disposition |
|---|---|
| A3-C1 | **Applied, with R0464.** A1 revision 5 keeps the clock's phase when a start finds it running and keeps `writing` = 1 across a write re-arm. D5.2 now says a write re-armed as a write continues the run; D7.1(d) expects that. The re-arm cases are in R0464's revision 5 sweep and A1.5. |
| A3-C2 | **Applied.** D5.1 takes positions modulo the track length and defines a saturated run's seam at the current write position; D5.3 scans cyclically, tests "wholly inside" cyclically, and neither applies nor counts a sector straddling the seam (Register row). D7.1(d) adds a run crossing word 0 and a seam inside a sector. |
| A3-C3 | **Applied.** D4.4 and Consequences add `src/machine/am_drive.c` to checks (2) and (3)'s participant lists. |
| A3-C4 | **Applied.** `am_bus_drive_attach` wires the drive (the `am_bus_display_attach` pattern); the sense lines cross as a value: `am_drive_sense_bits` → `am_bus_drive_sense_bits` → `am_chipset_disk_sense`; memory gains no `bus->drive` dereference; D7.1(f) checks both directions of field access. |
| A3-C5 | **Applied.** D4.6 keeps the mean at ≥ 1.15× and adds a separate worst-case figure: the longest field containing a synthesis and decode, measured with `AMINDS_ENGINE_PROFILE`, within the 20 ms PAL field budget. |
| A3-C6 | **Applied.** A1's `pending` ignores read words (A1 revision 5), and D5.4 specifies the three outputs with no medium (`quiet` 1, `generation` 0, `last_write_cck` kept). |
| A3-C7 | **Applied.** The fallback's shape (the chipset sets a flag the drive polls; no chipset→drive call), its three constraints, and that engaging it amends this ADR with its own Gate 2. |
| A3-C8 | **Applied.** D3.2 disposes of DRESB's write-protect flip-flops as **C-DM14** (no internal inhibit; a write armed after RESET is stored), with a Register row, and notes `:588-589` is about external drives while DF0's motor-off rests on `:321-322`. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** D5.2 bullet 1 lists only C-F2 gaps and a shut DMACON gate; completion, disarm and a write re-armed as a read reach bullet 2. |
| m-2 | **Applied.** D4.1: the drive tick runs only after a successful chipset tick. |
| m-3 | **Applied.** The generator row's trigger is Gate 3 closing without it committed. |
| m-4 | **Applied.** "WinUAE master, after the pin, inhibits the WORDSYNC interrupt … (a commit title)". |
| m-5 | **Applied.** I-DM2 says "set". |
| m-6 | **Applied.** The Model line says how the model was established (the session environment and commit trailers) and why the user settings did not govern it. |

## Gate 3 model

**Opus**, for both R0462 and R0464.
