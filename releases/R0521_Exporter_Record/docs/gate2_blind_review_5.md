# ADR-0069 revision 5 — blind Gate 2, attempt 5

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `94a9071c`; findings formed before reading attempts 1–4, with an explicit check for claims introduced by earlier dispositions. Recorded verbatim below, followed by the dispositions.

---

**Gate 2 recommendation: FAIL.** There is one BLOCKING finding, a one-line citation fix. There are also 5 conditions and 11 notes. The design (D1–D10) is sound and consistent with ratified ADR-0061, 0063, 0066, 0067 and 0068 as amended, and nothing sends the release back to Gate 0 or Gate 1. This verdict is a recommendation; approval is yours.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (claude-opus-5-5). Effort is `high`, read from `~/.claude/settings.json` `modelSettings`. The Machine Timing override does not apply, because that phase closed on 2026-08-24. No fallback was observed. I edited nothing. I formed every finding below before opening attempts 1–4.

## What is genuinely new
1. **A field counter the bus owns, `am_bus_t.fields_closed`.** It is keyed on ADR-0066 D3's wrap predicate. The watch's FIELD flag, the exporter's tick and /KBRST move onto it.
2. **Driver-set data in the hash.** `model_hash`, `pub_digest`, `pub_count` and the `group_hash[8]` out-channel are new fields on `am_line_t`.
3. **New drive state.** `medium_id`, and a per-word track-write tap at `am_drive.c:525`.
4. **An 8-group hash chain.** Group 0 is exactly R0520's hash, and a structure check pins the field coverage.
5. **AMBAR2 and `oracle barriers`.** The record names the first differing group, and a projection back to AMBAR1 keeps the R0518–R0520 chain.
6. **/KBRST and three new script events in both exporter builds.**

## §7.3 order and the boundaries
- **Scanline determinism** (the constraint above the order): strengthened.
- **Historical Fidelity:** no machine behaviour changes. The board's on-field cadence changes in one case (C1).
- **Architectural Correctness:** sound, apart from B1, C1 and C4.
- **Performance:** about +6 % host time, gated at +10 %, with a declared fallback.
- **§14.2:** respected. The watch and `am_machine_medium_id()` keep the HAL out of machine internals.
- **§14.4 / §6.3:** the watch's FIELD meaning is a HAL-facing contract and it changes. That is ratified through the ADR-0068 D5 amendment, but the board-side effects are not fully stated (C1).
- **§15.6:** `fields_closed` has one writer. `pub_*` follows the write stream's pattern.
- **§16.2 / §16.3:** no callback into the driver. The new tap is process-wide, per R-SK12's precedent.

**Is an ADR required (§7.5)?** Yes, and ADR-0069 is that ADR.

**Coverage.** I checked D2 member by member: `am_bus_t` (all 33), `am_chipset_t` (`den_rec` is its only pointer), `am_cpu_t`, `am_timing_t`, `am_cia_t` and its timers, `am_drive_t`, `am_memory_t`, `am_machine_t` and both models. Every member is either hashed or excluded by name.

## Findings

**B1 — BLOCKING (§6.4): D10 cites §2.3.1 for a claim that §2.3.1 does not carry, and that D9 contradicts.**
- **What the ADR says** (`0069:393-395`): "The rebuilt Reference exporter reproduces `golden/*/manifest.txt` … since D9 changes the instrument that produced them (Manifest §2.3.1)."
- **What §2.3.1 says** (`Manifest_v2.1:432`): the instrument is the Frozen Reference. §2.3.2 (`:436`) places the Reference in the machine-tree copy, and `reference/README.md` says "this tree is the instrument".
- **What D9 says** (`0069:332-338`): the exporter is shared tooling, not the Reference, and "§2.3.1's rule … is not engaged".
- So the parenthetical attributes to §2.3.1 the status of the exporter as "the instrument", which it does not carry.
- **Origin:** attempt 3's C8 disposition, left in place when attempt 4's C1 reframed D9.
- **Fix:** replace it with "since D9 changes the tool that produced them from the Frozen Reference (the §2.3.1 instrument, which D9 leaves untouched)".

**C1 — On the board, FIELD drives all of `ks_field`, not only the tick, and the Consequences understate it.**
- After D6, case (a) skips every part of `ks_field` for that field, not just the tick (`main.c:2467-2530`):
  - `gov_field_paced`, which presents (`gov_present_gated`), tracks audio and paces (`main.c:1301-1307`, `1256-1259`);
  - the input-port boundary;
  - the disk swap;
  - `ks_write_through`.
- The Reference board ran all of these on `timing.frame` (`8aa205e5:guest.c:850-854`).
- The Consequences say only "The board's field tick moves" (`0069:447-449`). Nothing moves, either: the tick is dropped for that field.
- **Fix:** either key the presentation, pacing and write-through on `timing.frame` and only the port boundary on FIELD, or disclose the effect and classify it as a Platform Output convention, with an owner and a trigger.

**C2 — Three attempt-4 dispositions are recorded as applied but are absent from the text.**
- **C3:** "attach initialises `trk_stream`/`trk_writes`". D3 never says so (`0069:140-151`), and D10's attach test lists only `pub_digest`, `pub_count` and `group_hash` (`:370-371`). It also omits `model_hash`, `trk_stream` and `trk_writes`.
- **C1:** the alternative "/KBRST in the new build only" with its rejection reason. §Alternatives does not carry it.
- **C2:** "pin [model_hash after /KBRST] in D10's check". D10's checks omit it (`:353-355`).
- **Fix:** add all three.

**C3 — D5's "R0522's board path follows the same order" conflicts with ratified board order.**
- ADR-0063 D1 (5) and ADR-0068 D5 (`0068:377-381`) put the board's disk change after the reset.
- In the exporter, a disk insert or eject is a script event, so it comes before /KBRST.
- **Fix:** state the difference and leave the disk change's place in the record to R0522.

**C4 — `medium_id` "placed after `cyl`" does not match "`am_machine_t` grows by 16 bytes".**
- Read literally, a `uint64_t` right after `cyl` pads `am_drive_t` by 16 bytes, not 8, so the machine would grow by 24.
- This came from attempt 4's N5 disposition.
- **Fix:** say "at an offset after `cyl` (the struct's end)", or drop the predicted figure.

**C5 — The R-SK13 closure does not supersede R0517 scope item 4.**
- Item 4 says the first difference is "named by field and line" (`R0517_Line_Loop.md:39-41`). D8 names a group.
- Gate 0 research §5 flagged item 4. The Register supersedes only item 3's "width per store".
- **Fix:** declare item 4 superseded ("named by group, D8").

**Notes**
- **N1.** `am_chipset.c:7602` is the comment; the assignment is at `:7603`. Attempt 4 had `:7603`, and the disposition changed it to the wrong line.
- **N2.** R0520 T12's assertion is at `test_hal_boundary.c:455-456`, not `:452`, which is a brace.
- **N3.** `sync_us` is not left zeroed by the reset: `enter_sync` copies `now_us` into it right after the `memset` (`am_kbd_model.c:340→315`).
- **N4.** R-0069-M2 (b): a failed `fopen` overwrites nothing. Only a short read does.
- **N5.** D5 says "the machine writes the last". The machine also initialises and resets `pub_digest`/`pub_count`.
- **N6.** D2 says the merge filters on "`den_serial` and `den_last_reset_key`". It filters on the reset key only.
- **N7.** §Amends says "ADR-0066 D3: the field boundary is D6's counter on every schedule". The F line and audio partition stay on `on_frame`; say so.
- **N8.** R-PA1 carries two trigger statements in one row.
- **N9.** D10's sweep item for the state file's "through a driver hook" is already done at HEAD (`STATE:81`).
- **N10.** Name R0508's `test_refexport` (which D9 touches) in D10's "unchanged" set. Its T1 still passes; I checked lines 25-33.
- **N11.** `reference/` also holds `README.md`. Note in R-0068-BOARD that the ROM's identity is absent from the board comparison.

## Checks that pass
- Group 0 is `am_machine.c:999-1012` unchanged.
- The frozen AMBAR checks still hold: `test_line_loop.c:123`, `test_line_loop_serial.c:135`, `test_hal_boundary.c:301`.
- R0520 T9's twin test still passes, because `clx_merged` is excluded.
- R0519's on-frame reset twin still passes.
- `check_input_boundary.sh` check (5) still holds: its first `am_machine_reset` match stays the initial reset, and there are still 2 barriers calls.
- These quotations carry their claims: `0061:609-611`, `0063` D2 (e) and R-SK7, `0066:104-109`, `0068:232-233` and `:430-431`, `0067:526-535`, `0034:667`, `export_format.md:66-67`, and the commit-qualified lines at `8aa205e5` and `cc18e5df`.
- The kept R0520 exporter's sha256 (`97679bfc…`) matches, and `fa06b2b9` equals the freeze (`6bb0a237`) for the machine and the exporter.

## Overlap with attempts 1–4
- All other dispositions are applied.
- My B1, C2 and C4 are exactly the class you asked me to watch for: dispositions that left or introduced claims their sources do not carry (attempt 3 C8; attempt 4 C1, C2, C3, N1, N5).
- C1, C3 and C5 are new in this attempt.

## Gate 2 verdict (a recommendation for Francesco's approval)
**FAIL**, on B1 alone. Before attempt 5:
1. Fix B1's sentence.
2. Apply C1–C5.
3. Take the notes as wanted.

Attempt 5 can be a short re-check of the changed text. Gate 3 stays escalated (`gate-new-mechanism-implementation`).

Files:
- /home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md
- /home/francesco/projects/Aminds/releases/R0521_Exporter_Record/docs/gate2_blind_review_4.md
- /home/francesco/projects/Aminds/src/hal/rpi4/main.c
- /home/francesco/projects/Aminds/reference/README.md
- /home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c

---

## Dispositions (applied in revision 6)

New facts checked against their sources before writing: `am_chipset.c:7603`, `am_kbd_model.c:315, 335, 340`, `test_hal_boundary.c:455-456`, `test_disk_drive.c:1279-1292` (the range from `cyl` to the end), `R0517_Line_Loop.md:39-41`.

| # | disposition |
|---|---|
| B1 | Accepted, the reviewer's sentence: the golden reproduction is because D9 changes the tool that produced the goldens from the Frozen Reference (the §2.3.1 instrument, which D9 leaves untouched) |
| C1 | Accepted, disclosure option: in case (a) the board's whole per-field hook skips that field; the input steps follow the golden exporter, the presentation, pacing and write-through effect recorded as C-0069-FLD (*Independent Components*) |
| C2 | Accepted: attach initialises `trk_stream`/`trk_writes`; D10's attach test lists all six fields; the /KBRST-new-build-only alternative added; the `model_hash`-after-/KBRST check added |
| C3 | Accepted: the board's disk change after the reset, against the exporter's disk events before it, left to R0522's record |
| C4 | Accepted: `medium_id` appended at the struct's end, inside the compared range; `am_drive_t` +8 |
| C5 | Accepted: R0517's scope item 4 superseded with item 3 |
| N1–N11 | Accepted: `:7603`; `:455-456`; `sync_us` re-copied by `enter_sync`; a short read only; the machine's writes stated; the merge filters on the reset key; ADR-0066 D3's amendment scoped to the HAL steps; R-PA1's one trigger; the done sweep item removed; `test_refexport` named; the ROM's identity in R-0068-BOARD |
