# R0525 — Independent Components: disk-image I/O (host half and machine half), R-0069-M2, and the sitting that carries R-0524-BOARD

**Model in force for this step: Sonnet** (Sonnet 5.5; Gate Model Policy default; no escalation for Gates 2–3: Gate 0 found a second instance of R0524's pattern, no new CPU or machine state, `src/machine/` untouched). **Gate 0 opened and done 2026-10-04**, the second release of the *Independent Components* milestone's order by risk (R0523, `releases/R0523_Independent_Components_Gate0/`: rank 2, risk to the Oracle "low", findings F9 and F10, sizing row R0525 with a *new ADR* expected). Research only: no `src/`, `include/`, `tests/`, `tools/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed. Full evidence, with every sweep and its dispositions: `docs/gate0_research.md` (cited **S1–S14**); one disclosed scratch experiment in `docs/gate0_scratch/` (**X1–X6**). Tree: HEAD `07a1f0c0`; `src/`, `include/` and `tools/` are those of R0524's frozen `833de0eb`.

Manifest v2.1 §17.3: the HAL-side models' host-facing halves receive "the state they display **or persist**" at line start and publish "the events they gathered" at the barrier; their machine-facing steps (the disk's are `am_machine_disk_insert`/`_eject`) run at the barrier against the bus process's state. ADR-0063 D3: "disk-image I/O reads the medium for write-back at a barrier, from the published medium write stream". The milestone's acceptance per release: the acceptance set passes the Oracle (ε = 0), and the component observes nothing outside rule (a)–(d), "a structural check, not a test" (Roadmap v2.1 §9B).

## Result

1. **An ADR is owed; the proportionate vehicle is ADR-0068 Amendment A2, not necessarily a numbered ADR (S10).** The release changes a HAL boundary (§6.3) and amends clauses of five ratified ADRs, but the design below changes **no observation and no timing**: the same device writes (LBA, count, bytes) at the same boundaries, the same swap order and outcomes. That is R0524's A1 test. A numbered ADR-0071 is warranted only if Gate 2 treats the persistence statement as a new normative commitment, or if Francesco chooses a second buffer (changed failure outcome) or a sliced load (changed timing). **Gates 2 and 3 do not escalate** (Sonnet); the independent blind Gate 2 Francesco requires stands, and the persistence requirement is verified by a Gate 3 differential harness against today's code, not argued.
2. **The design's shape (S6): a mirror published at the boundary, one writer per word.** Today's 880 KB shadow becomes the **published mirror**: the machine half, at the field boundary, compares live `bytes` with the mirror when `generation` moved, copies each changed sector into it and bumps a per-sector `pub_gen`; the host half writes the sectors whose `pub_gen` differs from its own `card_gen`, **from the mirror**, through the unchanged `am_storage_write_sectors`. No queue (so no overflow, no wait, no drop), no new memory, no machine change. This is the **ratified** mechanism (ADR-0059 A2.3 (3): comparison against a shadow when `generation` moves) with one change of direction: the card is written from the published copy, not from the live medium. The write-tap alternative (the literal ADR-0063 D3 reading) is rejected: the tap is single-owner and process-wide (the attached line owns it) and ADR-0059 A2.3 (2)/(3) ratified "nothing in `src/machine/` changes" and "comparison, not notification".
3. **Persistence is not weakened (S4, S6.5).** Today's guarantee is stated once, as G1–G8: a decoded commit is on the card by the end of its field; a failed run is retried every 50th frame; a swap never loses a committed sector and is **refused with the outgoing diskette re-inserted** if anything is outstanding (ADR-0059 A3.2 (6)); only changed sectors are written, by LBA, through the load's whitelist; not guaranteed: an undecoded track, a commit after the last boundary before a power cut, a card that never recovers. The design keeps every row; the evidence is a differential harness (S11), not the argument.
4. **A finding that differs from R0523's sizing text: the swap's "second buffer" buys nothing on one core (S6.4).** The storage unit holds **one** loaded-file record (`am_storage_rpi4.c:66-123`); a load of the incoming image replaces the whitelist the outgoing image's last sectors (decoded **at the eject**) need. The ratified order eject → write → load → insert is therefore forced with or without a second buffer, and on one core the bus is held for the same stop either way (**≈ 0.82 s today**: load 811 ms + insert 3.6 ms + write 2.7 ms to a first-commit 181–333 ms; no machine time passes; the audio refills at ±2 % for about 2 s after). The design keeps **one buffer, lent to the host half at the eject and returned at the insert**; the second buffer, a two-file storage unit and a load sliced across boundaries are registered together for *Components on Cores* (R-IC-DISKSTOP, R-IC-DISKCORE).
5. **R-0069-M2: the fix and its consequences were found out, not guessed (S7, X1–X6).** The script insert loads into a spare buffer (never the one the machine holds), then ejects, then inserts, in **both** builds. **No golden, no frozen test and no pin changes**: the three golden manifests have 0 `E` lines; SotA reproduced byte for byte by the fixed exporter (12,800 F lines, both builds); T7(b)'s AMBAR2 `3797d441…` and manifest `ef63c0d6…` are reproduced exactly; R0520 T8's output is identical. The defect is real and **silent**: a second insert that fails to read (a short file) leaves the unfixed exporter's REFUSED line and log identical but corrupts the inserted diskette, and the machine diverges from barrier 59,701 where Kickstart reads the boot block; the fixed exporter equals a run without that insert. Only a script with a second insert after a guest write, or a failing insert onto the inserted buffer, changes — to the correct behaviour — and none exists in the tree.
6. **C-0068-RPO classified; R-IC-QUIET resolved (S8).** The drain insert lives only in the non-Kickstart R-PO measurement images, driven by runners with no barrier and no host half: an *instrument's setup by a driver that has no barrier*, closed as a named self-expiring exception in the check (E-RPO); **no image changes**. `ks_quiet` and the view's live `generation` pointer are bound and never used (`am_storage_status` has no caller): the board stops binding them (a bound callback that reads the drive is itself a live read).
7. **R-0070-SWAP stays a residual, trigger fired and dispositioned (S9).** Its trigger is "R-0069-M2's release": this one. Comparing swaps on the board is a change of the comparison method (an ADR-0070 amendment, the shared record unit, the tool, the exporter's name resolution, the hash image running the swap) — a different creation criterion (§28.3) — and R0525's own change is **not visible to the hash**. Recommendation: a successor release of the milestone, before the first sitting that wants a swap compared; R0525's sitting does not wait for it.
8. **One sitting, two kernels, serves R-0524-BOARD and R0525 (S12).** Part A: `r0525-hash` with Bubble Bobble, keyboard and joystick and one Ctrl-Amiga-Amiga, at least 3,000 fields → `tools/board_compare.sh` `PASS over n fields` (R-0524-BOARD; it is **not** evidence for the disk path, `gen=0`). Part B: `r0525-bench`, two ADFs on the card, a Shell `makedir`, a swap away and back, a second write, a power cycle: the write-through before a swap, the swap's eject-decode and a power cycle reach the card. Cost is read from Part B's own counters. About 8 + 10 minutes of Francesco's time.

## What this release will do

1. A HAL unit `am_disk_io` (`src/hal/`, portable, the card side injected so a host test supplies a fake device): the machine half (`publish`, the swap's eject/insert steps), the host half (`persist`, `load`), owner tags on every member, the mirror, `pub_gen`/`card_gen`, the boundary count that replaces `g_machine.timing.frame` in the retry cadence (S6.2).
2. `main.c`: `ks_field` sequences port boundary → swap → publish → persist (today's order, still last); `ks_write_through`, `ks_write_through_arm`, `ks_sector_differs`, `ks_disk_swap` become calls into the unit; the storage view is split (a load view over the lent buffer, a write view over the mirror) and **no longer carries the live `generation` pointer or `ks_quiet`**; the status line's `gen=` read (`guest.c:1141-1143`) is left to R0528 (E-STATUS-GEN).
3. `tools/refexport/refexport.c`: R-0069-M2's fix in both builds (S7), `rx_state_t.inserted`, the insert into the spare; nothing else (R-IC-ADFSIZE is **not** bundled, §28.3).
4. `tests/check_component_observation.sh`: rows for the disk host half, the disk machine half, the board's access to the unit, the exporter's disk host half, E-RPO and E-STATUS-GEN; the five guard assertions that pin the old function names (`tools/check_rpi4_boot_image.sh:386-414`, `tests/check_board_hash.sh:242-246, 286, 292`) amended where they live; mutation runner.
5. This release's own `tests/host/`: the differential persistence harness, the exporter's M2 tests (a ROM-based test of the short-read case gated on the files' presence as R0522's are; a machine-layer test of the pending-track case), the check's mutation runner.
6. ADR-0068 Amendment A2 (Gate 1), annotated inline at ratification in ADR-0068 D5, D7, ADR-0063 D3, ADR-0061 D6, ADR-0059 A2.3 (3)/A3.2 (1), ADR-0069 D4 and its Register.

**Not in this release (Smallest Correct Change):** a second buffer, a two-file storage unit, a sliced load (R-IC-DISKSTOP); the write tap or any `src/machine/` change; the swap in the hash image and the comparison of swaps (R-0070-SWAP); the exporter's size check (R-IC-ADFSIZE); the status line and the LED (R0528); the retired periodic write-back's code in the storage unit; `kbd_input.c`, the port, `am_disk_select` (it is already the request mailbox and passes, O10).

## Gate 0 findings (2026-10-04)

- **G1 — the disk host half observes live machine state today** (S3): O1–O4 (the host function reads live `generation`, `bytes` and `timing.frame`; the card is written from live bytes), O6 (the load writes the buffer the machine reads, legal but unstated), O7 (a bound callback that reads the drive), O12 (the exporter). **A-0068-AUDIT's disk part does not pass today**; it passes at the freeze if the check holds. The drain (O11) and the request mailbox (O10) pass.
- **G2 — the board's reads happen at a boundary** (S2.1): every one of O1–O6 is made inside `ks_field`, bus idle, so each is barrier state (a) in value; what fails is structure, not a race. The exception outside any boundary is the status line's `gen=` (O9: R0528's) and C-0068-RPO's insert (O8).
- **G3 — the bus process writes `bytes` and `generation` mid-line, and the boundary can too**: the decoder at a run's end, and `am_drive_reset` at /KBRST (`am_drive.c:657`), so the publish step must run **after** the port boundary — it does, in today's order.
- **G4 — the ratified mechanism is comparison, not notification** (ADR-0059 A2.3 (3), `main.c:1575-1579`): the tap is single-owner and process-wide; a bounded stream cannot absorb a card that fails for a second and would need the comparison as its fallback.
- **G5 — the storage unit is single-file** (`am_storage_rpi4.c:66-123`): the swap's order is forced, and a second buffer buys nothing until the unit holds two files.
- **G6 — R-0069-M2 is latent in every script in the tree** (S1.3) and silent where it bites (X4).
- **G7 — the three golden manifests, T7(b)'s pins and the frozen exporter tests do not change** (X1–X6).
- **G8 — five guard assertions pin the old function names** (S1.4); nothing else does.
- **G9 — the exporter's oversize-file acceptance** (X5) is a separate defect against the board's size refusal (R-IC-ADFSIZE).
- **G10 — nothing in the machine changes**, so the Oracle (ε = 0, two runs identical at every barrier) cannot move and cannot see the disk host half; the stand-ins are S11's.

## Positions the amendment starts from (outline; the full list P1–P10 is in S10)

*Amendment A2 to ADR-0068 — disk-image I/O's two halves and their hand-off.* Status line: proposed; ratification Francesco's (§6.3).

1. **Context.** §17.3's host halves persist from published state; ADR-0068 D7 left disk I/O inline and named this release; the mechanism of ADR-0059 A2/A3 and the order of ADR-0061 D6 are ratified and kept.
2. **Decision.** (a) The inserted medium is bus-owned; the host half never names it; the buffer is lent at the eject and returned at the insert, and the exclusive-writer rule gains its host exception in writing, for both drivers. (b) The publication is the mirror with per-sector `pub_gen` (machine) and `card_gen` (host): no word has two writers. (c) The boundary order is today's, last in `ks_field`; the driver sequences, neither half calls the other. (d) The swap is five alternating calls; the refusal and today's failure outcome (the drive left empty on a failed load) are kept. (e) The persistence guarantee G1–G8 is stated once as normative text. (f) The exporter's script insert loads only into the buffer the machine does not hold; a refused insert changes nothing. (g) `ks_quiet` and the live `generation` pointer are unbound; C-0068-RPO is classified (E-RPO). (h) The check's new rows.
3. **What does not change** (stated, evidenced by S6.5 and the harness): the device writes, their order and boundaries, the swap's order and outcomes, the commit point, `src/machine/`, the comparison and the hash.
4. **Alternatives:** the write tap and the dirty bitmap by tap (P2/P3), a FIFO of snapshots (P4), annotate-and-whitelist (P5), **the second buffer** with a changed failure outcome and the two-file storage unit it needs, a sliced load, sub-structs or a translation-unit split of main.c.
5. **Consequences.** Five guard assertions amended; one check extended; the board image changes by a unit's worth; cost ≈ 0 on the host [inferred] and read from Part B on the board; the swap's stop unchanged and disclosed; **the one choice that is Francesco's**: second buffer now (S6.4) or kept for *Components on Cores*.
6. **Register.** R-IC-DISKCORE, R-IC-DISKSTOP, R-IC-ADFSIZE new; R-0070-SWAP restated; A-0068-AUDIT's disk part, C-0068-RPO, R-IC-QUIET, R-0069-M2 closed at the freeze; R-0524-BOARD carried to the sitting.

## The two questions Gate 0 raised, decided (2026-10-04, the orchestrator)

- **Second buffer now or later: later.** On one core it buys nothing (G5:
  the single-file storage unit forces eject → write → load → insert either
  way, and the bus is held for the same stop); it would change a failure
  outcome and need a two-file storage unit. Smallest Correct Change (§6.5)
  keeps one buffer, lent at the eject and returned at the insert; the second
  buffer, the two-file unit and a sliced load stay registered for
  *Components on Cores* (R-IC-DISKSTOP, R-IC-DISKCORE). A2 records it among
  its alternatives, so Francesco sees it at ratification.
- **The ≈ 0.82 s swap stop: not a question for this release.** It exists
  today, A2 leaves it unchanged, and it is disclosed and owned
  (R-IC-DISKSTOP). Removing it needs the second buffer or a sliced load, which
  is a timing change and a new ADR in *Components on Cores*.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-04** — the findings and positions above; `docs/gate0_research.md` (S1–S14), `docs/gate0_scratch/` (X1–X6: `rx_m2.patch`, `m2_experiment.sh`, `m2_results.txt`) |
| 1 | **TO DO** (Sonnet) — ADR-0068 Amendment A2 drafted (release-local `docs/adr_0068_a2.md`) and the spec (`specs/disk_halves.md`): the ownership table, `publish`/`persist`/`load` and the swap's five calls with their contracts, the boundary's body, the amended guard assertions, the check's rows, the differential harness's schedule and mutants, the exporter's tests, Gate 4 acceptance; **the second-buffer choice put to Francesco in its own words** |
| 2 | **TO DO** (Sonnet; independent blind review, saved in `docs/`, then Francesco's ratification) |
| 3 | **TO DO** (Sonnet) — the unit, `main.c`, the exporter fix, the check, the harness; deviations recorded |
| 4 | **TO DO** — Oracle ε = 0 on the three titles and two runs identical at every barrier (null by construction, run as the standing constraint); `verify`; both images 40/0; the host cost; **the sitting (S12)** |
| 5 | **TO DO** — freeze; register rows as S13 |

## Register rows

| row | action here |
|---|---|
| **A-0068-AUDIT** (disk part) | trigger consumed (this Gate 0): does **not** pass today (G1); closes at the freeze if the check holds; the status line's `gen=` → E-STATUS-GEN, owner R0528 |
| **C-0068-RPO** | classified (S8.1); closes at the freeze (E-RPO); reopening trigger: the R-PO runners gain a line watch, or those images' disk use changes |
| **R-IC-QUIET** | resolved at Gate 3 (S8.2); closes at the freeze |
| **R-0069-M2** | fixed at Gate 3 (S7); closes at the freeze |
| **R-0070-SWAP** | trigger **fired here** (R-0069-M2's release) and dispositioned: stays residual, owner the milestone, a successor release before the first sitting that wants a swap compared (S9) |
| **R-0524-BOARD** | carried into this release's sitting, Part A (S12); if not held it stays OPEN and is carried in every summary, never closed by lapse; a divergence reopens R0524 by a corrective release (A1's Register) |
| **R-IC-ORACLE** | trigger reached (this release's Gate 4): the Oracle's blindness to disk events recorded, the stand-ins in S11 |
| **R-IC-OBS-X** | re-read for disk (S13): no new item; (h)'s status-line reads named (E-STATUS-GEN) |
| **R-IC-DISKCORE** (new) | the mirror's words need a seqlock or epoch across cores; owner *Components on Cores*; trigger its Gate 0 |
| **R-IC-DISKSTOP** (new) | the swap's ≈ 0.82 s stop stays (second buffer, two-file storage unit, load sliced across boundaries); owner *Components on Cores*; trigger its Gate 0, or a sitting that judges the stop unacceptable (ADR-0059 A2-W3) |
| **R-IC-ADFSIZE** (new) | the exporters (and the research drivers) accept an oversize image, the board refuses it; owner R-0070-SWAP's release; trigger a script or `--adf` of another size, or that release |
| **E-IC-CITE** | `refexport.c:215-216` → `257-258` re-confirmed; the ADR text stands as ratified |
| the rest | untouched |

## Questions

**Not blocking Gate 1; the first is Francesco's at ratification, and Gate 1 puts it to him in its own words:**

- **The second buffer now, or kept for *Components on Cores*.** Recommended: kept (S6.4: it buys nothing on one core, the storage unit forces the order, the failure outcome would change, +880 KB). If he wants it now, the failed-load outcome changes (the outgoing diskette stays in rather than the drive left empty) and the amendment becomes a numbered ADR.
- **Whether the ≈ 0.82 s swap stop is acceptable as it stands** (it is unchanged by this release and disclosed; *"real time is Historical Fidelity"*): R-IC-DISKSTOP carries the remedy, and ADR-0059 A2-W3's own trigger is his judgement.

**For the orchestrator, not a stop:** M2's fix is made *inside* R0525 as the application of this release's ownership rule to the exporter's disk host half (R0523 §6 mapped it here; ADR-0069 Decision 2 says "its own release", which this one is by that mapping). If the strict §28.3 reading is that it needs a release of its own, it is a 14-line change that can be split off without touching the rest. The sitting's disk-image choice (which two ADFs are on the card, and which guest write the Shell session makes) is Francesco's bench knowledge; Gate 4's run sheet confirms it.
