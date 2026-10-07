# R0531 — Gate 0 research record: a directory header lost on the card after two makedirs

**Model in force: Fable 5.1** (`claude-fable-5-1`), the `gate-deep-investigation` subagent on its
frontmatter model; no fallback observed in this invocation (the first attempt of 2026-10-07 died on an
authentication error before writing anything — recorded here, rule 14). **Effort:** no `effortLevel`
is set for this model in either settings file (`~/.claude/settings.json` carries one for
`claude-opus-5-5` only; the project's `.claude/settings.json` holds a `permissions` block and nothing
else), so the harness default was in force.

Research only: no edit to `src/`, `include/`, `tools/`, `tests/`, `docs/adr/`, `reference/`; nothing
committed; the ADFs and the ROM read in place or as scratch copies; **no ROM or ADF content byte is
quoted** (hashes, block numbers, structure fields and names only). Logs `logs/r0531_*`. Tree: HEAD
`7b25ef90` at the time of writing; host libraries `build-r0528/libaminds_machine.a` (new machine) and
`build-r0528/libaminds_reference.a` (Frozen Reference), both stamped `d5420e39…-dirty`; the drive source
is byte-identical in function in both trees (`src/machine/am_drive.c` `45f8f076…`,
`reference/src/machine/am_drive.c` `cb96fdc4…`: the diff is the R0517/R0521 taps, `medium_id`, and
comments). Inputs: `~/Amiga_Floppy/Wb13_1.adf` `921ccb7e…`, `card_wbtest_p1.adf` `d433aa93…`,
`card_wbtest_hang.adf` `cd013e91…`; ROM `ee05862d…` (Kickstart 1.3, 34.5).

## S1 — The card's diskette, read structurally (`gate0_scratch/ofsdiff.py`, `fields.py`)

Changed blocks against the original: 880, 885, 886, 1295, 1298, 1299, 1573, 1585, 1586 (nine, as the
finding says). What they are, by OFS fields:

| block | track/sector | before | after |
|---|---|---|---|
| 880 | 80/0 | root, `bm0` = 1573 | root, `bm0` = 1586, slot 6 → 1584, slot 7 → 1573, date minute 1102 tick 1839 |
| 885, 886 | 80/5, 80/6 | header + data of a root file `.info`, 70 bytes | the same file rewritten, 64 bytes, date 1102:1927 |
| 1295 | 117/8 | `Utilities` directory header | date only (1102:2674) |
| 1298, 1299 | 118/0, 118/1 | `Utilities/.info`, 101 bytes | the same size, its embedded date rewritten (1102:2745) |
| 1573 | 143/0 | the bitmap block | directory header `B`, parent 880, `next_hash` 0, date 1101:1152 |
| 1584 | 144/0 | a stale `SetMap.info` header remnant | **unchanged** — yet root slot 6 points at it |
| 1585, 1586 | 144/1, 144/2 | data blocks of the old bitmap's neighbourhood | two bitmap blocks (the FS allocates a new bitmap block at each flush; the root names 1586) |

So: `A`'s header (which Kickstart 1.3 allocates at 1584 — the host confirms it, S2) never reached the
medium; the root's slot 6 → 1584 did. Two further facts the finding did not list: root slot 7 points
**directly** at `B` (1573) whose `next_hash` is 0, which orphans 885; and the root file `.info` is not an
icon but a **name-list file** (4 bytes, a date, then icon names — present on the original disk already,
with 1989–1991 dates in root, `Prefs`, `System`, `Utilities`; its writer is not identified and is not
needed here), rewritten in the session with the name `Shell` dropped, 70 → 64 bytes — which is why
Workbench shows no Shell icon. The dates order the session: `B` created at minute 1101; a later flurry
at minute 1102 (root rewritten at tick 1839, root `.info` at 1927, `Utilities` at 2674,
`Utilities/.info` at 2745) that the sheet's two makedirs do not account for — Workbench's own writes
after something Francesco did (closing windows, most likely; not reproduced, not needed). R0529's
`card_wbtest_hang.adf` shows the same per-directory list rewritten for `Expansion` (16 bytes = an empty
list), 1584 = `A`, 1586 = `B` appended after 885 (`885.next_hash` = 1586), bitmaps at 1587/1588.

**[CORRECTED 2026-10-08, A2 revision 2, condition C1 of the blind Gate 2 attempt 1 (`docs/gate2_blind_review_1.md`); the
text it replaces is kept below so the record shows what was wrong.]** The paragraph argued that the board's counters clear
the host half by arithmetic: `gen` 10, `wt_commits` 9, `wt_sectors` 10, "nine distinct blocks changed on the card and the
root was decoded twice (once per makedir), 9 + 1 = 10". That argument does not hold, for two reasons found by the review.
(1) **The card file is not the end state of the captured session.** `logs/r0528_P1.log:62` loads the fresh copy (`921ccb7e…`)
at the start of the captured session; `logs/r0528_P1.log:138` shows a second boot loading `1d62d09e…`, and that session
shows `gen=0` throughout; the file read at Gate 0 (`d433aa93…`) is neither of those, so **an uncaptured later reboot wrote
the card file again** [inferred]. Its nine changed blocks therefore mix sessions, and nothing in the file can be attributed
to the captured session alone. (2) **"The root decoded twice (once per makedir)" is wrong**: on the host the root block
(880) changes in runs 1, 3, 5 and 7 of the two-makedir session (`logs/r0531_new_min2.log`) and the board-faithful variant
ends at `generation` 8 for two makedirs (`logs/r0531_new_full2.log`); the board's 10 includes the Workbench's own writes
and is not 9 + 1. **What the counters do carry** is narrower and is what the exoneration rests on, together with S2: at the
end of the captured session `gen` = `wt_sectors` (10 = 10) and `wt_failures` = 0 (`logs/r0528_P1.log:100-102`): every
generation step of the medium was persisted and none failed. The loss is shown to be in the medium by S2, with no card and
no host half at all, identically on both machines.

*Superseded text:* "**The board's own counters exonerate the host half** [inferred from arithmetic]: `gen` 10 over the
session with `wt_commits` 9 and `wt_sectors` 10; nine distinct blocks changed on the card and the root was decoded twice
(once per makedir, S2 shows the pattern), 9 + 1 = 10. Everything the medium ever held reached the card; whatever is missing
was never decoded into the medium."

## S2 — Host reproduction (`gate0_scratch/lostsector.c`, `mkss.py`)

A scratch copy of `Wb13_1.adf` whose `s/startup-sequence` (806 bytes, blocks 1184 and 195, data
checksums recomputed) is replaced by `makedir df0:A`, `makedir df0:B`, `wait 10` (`ss_min2.txt`; copy
sha256 `aca2469a…`). The harness boots the machine (either library, same source), polls the drive after
every `am_machine_step`, and at each end of a written run (`recording` 1 → 0, or `wspan_first` moving)
decodes the whole ring itself: for each `$4489 $4489` it checks format, track, both checksums,
replicates `span_inside_run` exactly as `am_drive.c:303-317` writes it, and asks whether all 542 words
were written by this run and whether the medium already holds the decoded content. It diffs the medium
after each run and dumps it at the end. **Both machines, 3,000 fields** (`logs/r0531_new_min2.log`,
`logs/r0531_ref_min2.log`): seven runs, byte-identical output media.

| run | field | track | `first` | N words | last sector in the stream (`togap` = 1) | model | medium change |
|---|---|---|---|---|---|---|---|
| 1 | 646 | 80 | 5437 | 6,815 | sector 1, valid | **refused** (content unchanged, so no loss) | 880 |
| 2 | 678 | 144 | 170 | 6,815 | sector 7, valid | refused, same | 1584 (`A`) |
| 3 | 710 | 80 | 1515 | 6,815 | sector 9, valid | refused, same | 880 |
| 4 | 829 | 144 | 1035 | 6,815 | sector 8, valid | refused, same | 1585 (`B`) |
| 5 | 862 | 80 | 2682 | 6,815 | sector 10, valid | refused, same | 880, 885 (`.info.next_hash` → `B`) |
| 6 | 1044 | 144 | 3607 | 6,815 | sector 1, valid | refused, same | 1586 (bitmap) |
| 7 | 1076 | 80 | 4788 | 6,815 | sector 3, valid | refused, same | 880 (`bm0`, `bm_flag`) |

Three facts fall out. (i) **Every Kickstart 1.3 track write is 6,815 words** — 481 more than the
6,334-word PAL revolution — so every run saturates (`wspan_len` = 6,334); ADR-0061 already records this
(H-DM1's second clause, falsified at R0462's Gate 4: "6,815 words … 1.076 revolutions"). (ii) **In every
run the model refuses exactly one valid sector: the last one in the stream** (its sync at stream offset
6,272 = 830 gap words + 10 × 544 + 2; `togap` = 1). (iii) **Which sector is last rotates with the phase**
(1, 7, 9, 8, 10, 1, 3 here): trackdisk writes the eleven sectors in the order its buffer holds them.
A makedir is three track writes (root, header, root again) plus a lazy bitmap flush (bitmap, root) a
few seconds later; all land within ~4 s of the command, before the motor-off — so the "unflushed
AmigaDOS buffer" alternative is excluded for the makedirs.

## S3 — The mechanism, in the code (`src/machine/am_drive.c:303-317`, identical in `reference/`)

```c
    uint32_t offset = (start + len - (uint32_t)drive->wspan_first) % len;
    if ((offset + count) > (uint32_t)drive->wspan_len) {
        return 0;
    }
```

`span_inside_run` measures a sector's offset **linearly from `wspan_first`** and compares it with
`wspan_len`, which **saturates at one revolution** (D5.1). For a 6,815-word stream the last sector's
sync lies at linear offset 6,272, so `offset + 542 = 6,814 > 6,334` and the sector is refused — but its
542 words are all in the ring (positions `first+6272 … first+6333`, then `first+0 … first+479`, the
latter overwritten by the stream's tail, which is exactly where trackdisk's 830-word leading gap is meant
to absorb the overrun), they are the **newest** content of every position they occupy, and they are
contiguous in stream order. The sector does **not** straddle the seam (the edge after `wspan_last` =
`first+480`): the second clause passes it. So the sector is "wholly inside the closed run" in ADR-0061
D5.3's own words ("only sectors lying wholly inside the closed run, with the inside test also taken
modulo the track length") and the implementation's first clause says otherwise. **The defect is in the
arithmetic of the saturated case, not in the rule**; the saturated-run register row of ADR-0061 ("A
saturated run's seam … neither applied nor counted — trigger: a guest write longer than one revolution
losing a sector", `docs/adr/0061-drive-and-medium.md:827`) has fired, though not at the seam.

Why it stayed hidden: the refused sector is "neither applied nor counted" (D5.3), so `bad_sectors`
stayed 0 at every Gate 4 ("eight times … with no bad sector"); it is invisible unless the last sector
is the one whose content changed; and the existing seam test (`tests/machine/test_disk_drive.c:1200-
1225`) writes 6,934 words of `$AAAA` — no sector at all — so it asserts the saturation and the seam's
position but never that a saturated stream's trailing sector is applied.

## S4 — How often (`logs/r0531_sweep_new_w*.log`, `logs/r0531_*min30*.log`)

- **Rotational-phase sweep** of the two-makedir disk on the new machine: the drive's `word` set to
  0, 288, 576, …, 6048 before the boot (scratch only — a phase shift and nothing else). 22 phases × 7
  runs = 154 runs, **18 losses (11.7 %, ≈ 1/11 as the mechanism predicts); 14 of 22 sessions lose at
  least one sector**, 4 of them two. Lost: the root block (track 80 sector 0) 11 times, `A` or `B` or
  the bitmap on track 144 7 times. **[Corrected, Gate 1 and revision 2:** by the logs the 18 are the root block 9, block 885
  (track 80 sector 5) once, track 144 eight; `docs/check_citations.py` recomputes it.**]**
- **The board's walker signature reproduced:** phases 2016, 2880 and 3456 lose **track 144 sector 0 =
  block 1584, `A`'s header**, with 1585 and 1586 applied; R0530's OFS walker then reports the same
  inconsistency as on the card (root slot 6 → 1584, 1584 a stale `SetMap.info` remnant with no data
  blocks). `logs/r0531_sweep_new_w2016.log`. **[Corrected, Gate 1 and revision 2 (C2):** phases 2016 and 2880 lose exactly
  block 1584; phase 3456 loses 1584 and 1585. And only the walker's signature (the same four findings, all on 1584)
  reproduces exactly; **the allocation does not**: on the card the directory `B` is at block 1573 and 1585/1586 are two
  bitmap blocks, on the host (phase 2016) `B` is at 1585 and the bitmap at 1586.**]**
- **Thirty makedirs** (`ss_min30.txt`, copy `908bd33d…`), 6,500 fields, both machines: 71 runs,
  **11 losses** (the root 4 times, headers and bitmaps on tracks 116, 123, 144, 147, 159), `generation`
  60 against 71 decodable changes; the output media of the two machines are **byte-identical**; the walk
  finds hash slots pointing outside the disk, headers with foreign keys, and a bitmap disagreeing with
  the tree on hundreds of blocks (`logs/r0531_new_min30_6500.log`).
- **The board-faithful variant** (`ss_full2.txt`: the original startup-sequence with `LoadWB`/`endcli`
  replaced by the two makedirs; copy `a65cf37a…`) shows the same seven runs at fields 2,927–3,326
  (`logs/r0531_new_full2.log`), no loss at that phase.

## S5 — The scratch fix (`gate0_scratch/span_inside_run_saturated.patch`), evidence only

The first clause applied **only when the run is not saturated** (`wspan_len < len`), the seam clause
unchanged — one condition. Compiled into scratch copies of both drive sources and linked ahead of each
library (`ls_new_fix`, `ls_ref_fix`; nothing in the tree touched): the thirty-makedir disk ends with
**0 losses, `generation` 71, 30 directories, the bitmap and the tree in agreement, both machines
byte-identical** (`logs/r0531_fix_*_min30_6500.log`); phase 2016 of the two-makedir disk now holds
`A` at 1584 and `B` at 1585 (`logs/r0531_fix_new_w2016.log`). For an unsaturated run the change is a
no-op (the clause is kept); for a saturated run the surviving seam clause accepts exactly the spans
that do not contain the seam edge in their interior, which is D5.3's text. The goldens are not affected
by construction: the Workbench boot arms no write (R0462's Gate 4 note), and the fix changes a medium
only when a stream's last sector differs from the medium.

## S6 — The alternatives, dispositioned

- **Unflushed AmigaDOS/trackdisk buffer at power-off:** excluded for the makedirs (S2: every write of
  a makedir lands within seconds; the board's `gen` reached its final 10 at t = 135 s with the drive
  stopped and the power cycle later). For the minute-1102 flurry the medium's state (slot 7 → `B`
  directly while `B.next_hash` = 0; the root's date earlier than `.info`'s) is **consistent with one or
  two further last-sector losses** in that flurry [inferred, not reproduced — Workbench was not driven
  on the host]; it is not load-bearing for the mechanism.
- **Publish/persist (`am_disk_io.c`) missing a sector:** excluded by S2 (the loss is in the medium itself on the host,
  with no card at all, identically on both machines, with the same four walker findings) and by the board's counters
  `gen` = `wt_sectors`, `wt_failures` = 0. **[Corrected, revision 2 (C1):** the first version rested this on "S1's
  arithmetic", which does not hold (see S1's correction); the card file mixes sessions.**]**
- **A sector straddling the index or the seam:** not this. Runs cross word 0 routinely (`crosses0 = 1`
  in every logged run) and decode correctly; the refused sector is contiguous and does not straddle the
  seam.

## S7 — Primary sources

The Authorized Technical Ground Truth is not what decides this finding: no AHRM or RKRM node describes
a drive "accepting" a sector — a drive records bits, and the acceptance rule is the project's own
convention (ADR-0061 D5.3, C-DM8, the seam row). The implementation contradicts that convention's own
wording in the saturated case (S3). What the sources do establish is the layout the stream has — RKRM: Devices
Appendix C node015B (the drive's own citation, `am_drive.c:7-9` and `:132-156`; not re-opened here): a gap of nulls first, then eleven sectors with
no gaps between them, each sector carrying "sectors until end of write" — which is why a write of
1.076 revolutions overruns harmlessly into its own gap on a real diskette, and why the last sector in
that stream must be applied.

## S8 — Instruments and logs

`docs/gate0_scratch/`: `lostsector.c` (the harness; build `gcc -O2 -I include lostsector.c
build-r0528/libaminds_machine.a`, or `-I reference/include … libaminds_reference.a`; usage `rom adf
fields dump [word0]`), `mkss.py` (startup-sequence rewrite on a copy), `ss_min2.txt`, `ss_min30.txt`,
`ofsdiff.py`, `fields.py`, `catfile.py`, `ofs.py` (R0530's walker, guarded against out-of-range block
numbers), `span_inside_run_saturated.patch` (the S5 scratch fix, as text for Gate 1). Logs:
`logs/r0531_new_min2.log`, `r0531_ref_min2.log`, `r0531_sweep_new_w{288…6048}.log`,
`r0531_{new,ref}_min30.log` (4,500 fields), `r0531_{new,ref}_min30_6500.log`,
`r0531_fix_{new,ref}_min30.log`, `r0531_fix_{new,ref}_min30_6500.log`, `r0531_fix_{new,ref}_w2016.log`,
`r0531_new_full2.log`. The scratch disks and the scratch libraries lived in the session scratchpad and
were deleted at the end; they are reproducible from the original and the scripts.
