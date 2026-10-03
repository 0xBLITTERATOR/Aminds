# ADR-0066 revision 7 — blind Gate 2, attempt 7 (2026-10-03): PASS WITH CONDITIONS

Reviewer: a seventh subagent (Opus). *"The decision in revision 7 is now deterministic on every schedule I traced, and nothing in it contradicts Manifest v2.1 or a ratified ADR outside the declared Amends."* No blocking finding; five conditions and seven minors — all applied the same day as **revision 8**, the text before Francesco.

## Dispositions (the author's, 2026-10-03) → revision 8

| condition | disposition |
|---|---|
| R1 "merged bits" left in D6, D4's close, Amends D2 (e), spec §2; the hashed form when nothing passes; the by-name order; the reset-only digest's barrier | applied — the **post-filter mask**, one 16-bit value at every boundary's first barrier, zero when nothing passes; order: serial, reset-only digests in serial order (at the first barrier whose serial is greater), the record's digest by named field, the mask |
| R2 the hand-off cannot work (Denise cannot know k) and there are three writers | applied — three short critical sections under one lock, no waiting; both interleavings traced to the same merged set |
| R3 the counts (nine calls in six files, `test_audio_output` a comment) and the incomplete sweep; a §36.2 rule | applied — R-DN2 lists every file by class with the rule: frozen release tests retargeted or replaced, never edited; shared suites amended where their assertions live |
| R4 the `BPL1DAT` side array's bound | applied — 256, the register-entry bound (spec §1) |
| R5 who owns the bus-side record state | applied — `am_bus_t`; untouched by `am_chipset_reset` and `am_bus_reset`; `(frame, vpos)` after `am_timing_reset`; the ring excepted from check (5) |
| minors | applied (the hpos-0 entries' real source: writes after `am_machine_init`; PAL only, NTSC refused at init; T5's deferred run as a test-only configuration; `lines_ended` excludes reset-only serials; the ring's two owners; the real reason for the bus's predicate at the wrap; the digest by named field) |

---

## The report, verbatim
VERDICT: PASS WITH CONDITIONS

This is my recommendation for Francesco's approval, not a completed gate. I modified no repository file.

The decision in revision 7 is now deterministic on every schedule I traced, and nothing in it contradicts Manifest v2.1 or a ratified ADR outside the declared Amends. Five fixes are owed before ratification: one is wording left over from N1, one is the cores hand-off clause, one is an incomplete migration sweep, one is a capacity bound with the wrong justification, and one is the ownership of the bus-side record state. None of them changes the decision.

PRIOR FINDINGS:

| # | Status | Evidence |
|---|---|---|
| N1 (hash after the filter) | PARTIALLY MET | **The fix itself holds.** D4 (ADR line 109) and spec §4 now say the first barrier hashes the bits it ORed into `clxdat` after the filter. I re-traced every case, and the post-filter set and live `clxdat` match on both schedules. A `RESET` at k = 1 in line S: host and cores both OR nothing. A `RESET` in serial j of a k-line step: same pre-filter set whenever j ≤ S+k−2, and fully dropped when j = S+k−1. A `RESET` in the still-open S+k after the hpos-0 crossing: the filter key is bus state, so all is dropped on both. /KBRST in `on_frame` (main.c:2415): the reset-only S_new is S+k−1, and the accumulators are either cleared or fully filtered. A machine reset between calls: the reset-only serial ≤ S−1 is inside the wait. **What remains:** D6 ("the delta merged at that barrier"), D4's closing sentence ("carries the merged bits"), Amends D2 (e) ("the merged delta") and spec §2 ("hashes the merged bits") still use "merged". D4 itself uses that word for the pre-filter set taken from the accumulators ("what is merged is cleared"). The hashed form when nothing passes is also not stated (R1). |
| P1 Amends vs D3 | MET | ADR lines 162–163: ADR-0044 D2's call site is now `am_bus_deliver_rows`, ADR-0037 D5's accessor is the ring slot, and C3's lifetime is the `on_line` call. |
| P2 checks (5), (7) | MET | D7 and Amends retarget check (5) under ADR-0044 C2; check (7) now carries `am_bus_deliver_rows` and the ring reader. |
| P3 the seven files | PARTIALLY MET | The release doc's `main.c` claim is corrected. But the counts are wrong (§6.4): `test_audio_output.c` contains no call, only a comment at line 454. Real `am_chipset_display_line(` calls are 9 in 6 files: quiescence 3, interlace 2, sprites 1, playfield 1, trace 1, display_sink 1. "15" counts mentions. The sweep is also incomplete (R3). |
| P4 two writers | PARTIALLY MET | The hand-off is stated, but it is neither complete nor safe as worded (R2). |
| P5 sink-less ring; depth on cores | MET | D3: `am_bus_deliver_rows` runs without a sink, and the depth is the record queue's plus one. |
| P6 R0517 §2; attach in serials | MET | Covered in D6, Amends, spec header and release doc lines 67–69. The §1/§2/§3/§5 headings exist in `line_loop.md`. |
| P7 `last`'s tag; reset-only on host | MET | D4: tag 0 means none; a reset-only record is processed synchronously at `am_machine_reset`. |
| m "before clock 1's ENGINE entries" | MET | D2. |
| m ring excepted from reset | MET | D2 and spec §1. |
| m `on_frame` on cores | MET | D3. |
| m spec §2 close rule | MET | Spec §2: "at hpos == 0 (a machine reset closes its record itself)". |
| m Status line lists all three ADRs | MET | ADR line 3. |

BLOCKING FINDINGS:

(none)

CONDITIONS:

R1. **D4, D6, Amends D2 (e), spec §2: finish N1 in every place, and fix how the merge is hashed.**
- Replace each remaining "merged bits" / "merged delta" with "the post-filter mask ORed into `clxdat`".
- Hash it as one 16-bit value, at the boundary's first barrier, on every boundary, including when it is 0.
- "ORed" means the operand of the OR, not the bits that newly changed in `clxdat`. Both readings are deterministic, but Gate 3 needs one.
- Fix where the new fields sit in R0517 §3's by-name order: serial, then any reset-only digests, then the record's digest, then the mask.
- A reset-only digest goes into "the next barrier in serial order". In the /KBRST case the barrier for S_last runs after S_new has closed, so "the next barrier that runs" can be read both ways.

R2. **D4: replace the hand-off with mutual exclusion that covers all three writers.**
- **Denise cannot see the trigger the hand-off relies on.** "Publishes `due`/`last` for the serials the boundary waits for" assumes she knows S+k−2. She does not know k until the bus's step ends. If she pauses after every replay until a merge, then with k ≥ 3 she stops after S while the bus waits for S+1: deadlock.
- **There are three writers, not two.** D4's "two writers" contradicts D7 (14). Clearing the accumulators on a reset is also a write, whether from a `RESET_INSTR` during replay or from processing a reset-only record.
- **The fix.** Make the fold, the reset's clear and the merge's read-and-clear three short critical sections under one lock, with no waiting outside them.
- **Why this is enough.** S+k−1's bits stay in `clx_work` until its fold, so no third accumulator is needed. I checked both orders:
  - fold before the merge: `due` already includes S+k−2, `last` is S+k−1 and is not taken;
  - merge before the fold: it takes `due` plus `last` (S+k−2);
  - a reset's clear before the merge leaves nothing to take; after it, every bit taken predates the reset and the filter drops it.
  
  The merged set is the same either way. On the host this holds trivially.

R3. **R-DN2 and the release document: correct the counts (P3) and complete the sweep, with a §36.2 rule for frozen tests.**

Files the sweep is missing:
- **Single-TU tests that `#include "am_chipset.c"` and read Denise fields:**
  - `releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c` (`chip.clxdat` at lines 130–138, `clx_cpf_lut`, `g_clx_hits_lut`)
  - `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c` (`den_sr`, `den_hist` at lines 118–122)
  - `releases/R0484_Denise_Serializer_Step/tests/host/test_denise_serializer_step.c`
  - CMakeLists.txt 1116–1134
- **Tests linked against `aminds_machine` that read fields with no live copy (D5):**
  - `releases/R0505_Copper_Skip_Instant/tests/host/test_copper_skip_instant.c:49–54` (`den_color`)
  - `tests/machine/test_sprite_dma.c:418–547` (`spr_data/datb/armed`)
  - `tests/machine/test_bitplane_dma.c:1733` (`bplcon1/2`)
- **Release host tools:** `ks_hand5_write_stream.c:431` and `ks_disk_run.c:141` (`den_color`).

The rule to state: frozen release tests are never edited. They are retargeted to `aminds_reference` in CMake, or replaced by R0518 tests. The shared suites under `tests/machine` are amended where their assertions live.

R4. **Spec §1: the `BPL1DAT` side array's 64 slots carry the wrong justification.** CPU and Copper `BPL1DAT` writes are bounded by the slot rate, not by landings. With the Copper on even slots and the CPU on odd ones, about 113 per line is possible. Size the array to the register-entry bound (256) or derive a real bound. As written, a legal program fails with `AM_ERROR_CAPACITY` for a reason the record does not support (No Magic).

R5. **D1, D5, spec §1: name who owns the bus-side record state.**
- Say which structure holds `line_serial`, `last_reset_key` and the records.
- State that neither `am_chipset_reset` (called for `RESET_INSTR` and machine reset) nor `am_bus_reset` touches them. The checks' "every field its own reset line" discipline would otherwise sweep them, and the serial would restart.
- The record opened by a machine reset takes its `(frame, vpos)` after `am_timing_reset`.
- D7 (5) excludes the row ring from "every field its own reset line".

MINOR:
- **D2's examples of `CPU` entries stamped hpos 0 are wrong.** `am_machine_reset` itself ticks to cck 20 (vector fetches plus the remainder, am_machine.c 144–216), so a harness's writes after it, and the CPU's after a nested /KBRST reset, are stamped 20. The only real source is writes after `am_machine_init`. The rule is right; correct the examples (§6.4).
- **NTSC.** "PAL only" sits in D1, but `am_machine_profile_a500_ntsc` still ships, and the replay `first_hpos..226` would skip h = 227 on NTSC long lines. Either refuse NTSC in the new machine or replay to the record's last clock.
- **Spec T5's deferred-schedule run** needs a record queue and a ring deeper than the host's two. State it as a test-only configuration.
- **`lines_ended`:** say whether reset-only serials count. Barriers exclude them.
- **§15.6 on the ring:** the bus releases slots in a Denise-owned ring. State that the bus owns the read index and Denise owns the slots and the write index.
- **D3, "where it cannot see `units`":** the ring slot does carry `units`. The actual reason is that at the wrap the row may not exist yet. Say so.
- **The record digest's serialisation:** specify by named field, including how the `BPL1DAT` side words enter, per R0517 §3's no-struct-bytes rule.
- **§6.4 checks that passed:**
  - the reset scan figures (0 resets in 77 M, 95 M and 359 M steps);
  - the R0517 section numbers;
  - check (5)'s text in `check_bus_discipline.sh`, about lines 240–255;
  - check (7) and check (13) in `check_denise_structure.sh` (lines 66–69 and 160–163);
  - Manifest §17.6's "barrier N+1, the first step boundary at or after line N+1's last clock", which matches D4's S+k−2 rule;
  - ADR-0063 D4 (b)'s "line N−1 at barrier N", which needs no amendment.

Files reviewed:
- /home/francesco/projects/Aminds/docs/adr/0066-denise-process.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/docs/gate2_blind_review_6.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/R0518_Denise_Detached.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/docs/reset_scan/README.md
- /home/francesco/projects/Aminds/releases/R0517_Line_Loop/specs/line_loop.md
- /home/francesco/projects/Aminds/docs/adr/0063-scanline-barrier-and-merge.md
- /home/francesco/projects/Aminds/src/machine/am_bus.c, am_machine.c, am_chipset.c
- /home/francesco/projects/Aminds/src/hal/rpi4/main.c, am_fb_rpi4.c
- /home/francesco/projects/Aminds/tools/refexport/refexport.c
- /home/francesco/projects/Aminds/tests/check_denise_structure.sh, check_bus_discipline.sh
- /home/francesco/projects/Aminds/CMakeLists.txt
- /home/francesco/projects/Aminds/Aminds_Development_Manifest_v2.1.md (§17.6, §36.2)
