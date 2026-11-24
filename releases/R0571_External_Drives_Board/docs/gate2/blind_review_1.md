# R0571: blind Gate 2 review of ADR-0092 draft 1, the spec and the Gate 0 research, attempt 1

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); Gate 2 by rule 13's escalation.
- **Input:** `r0571-gate0` at `8c83b9d9`, read as a git archive in `/home/francesco/aminds-build/r0571-review1/tree/`, plus `r0568-gate0` (`aed77d0c`) read-only.
- **What was read:**
  - CLAUDE.md, Manifest v2.2 §4.4 and §7.5, Roadmap v2.4 §9B, the state file, and the Gate 0 and concurrent-release protocols;
  - ADR-0091 and the clauses the drafts cite in ADR-0020, 0059 (D3, A2, A3), 0060 S3, 0070, 0071 D6, 0084 D3.5 and 0086 D7;
  - all seven R0571 drafts;
  - the code at its anchors: main.c, guest.c/.h, am_storage_rpi4.c, am_disk_io.c, am_disk_select.h, am_machine.c/.h, link.ld, mmu.c/.h, both CMakeLists, board_compare.sh, check_rpi4_boot_image.sh, check_flip_mbox.sh, check_r0463_line_spelling.sh, refexport.c and FatFs (`ff.c:1905-1921`, `ff.h:200`, ffconf.h);
  - `PLATFORM_INPUT_MILESTONE_STATE.md:296-297`;
  - R0568's diffs.
- **Re-run:** the AHRM sweep of G0 13.1, which gave the same result.
- **Nothing written, built or run.**
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: BLOCKED.** The architecture holds. Two citation failures block it, and one of them is the cost W1 was put to Francesco on. Ten conditions follow. This is a recommendation for his decision, not a gate pass.

## BLOCKING

**B-1. W1's cost rests on a write path that ADR-0059 A3 replaced.**
- **Where it appears:** `adr_0092_draft.txt:96`; Release Document `:102` (K3); `ratifica.txt:25`; `gate0_research.md:302-303` and `:575`; the question at `gate0/risposte.md:38`.
- **What is wrong:** they state "ADR-0059 A2-W4: 35 ms each", so about 70 ms for two drives. But A2-W4 measured the pre-A3 path. A3 (R0482, `0059:1442-1548`) made one commit a single block write.
- **What the board measured:** later commits take 2,677 to 2,727 µs; the first commit after idle takes 181,042 to 333,018 µs, with `wt_long_stops=4` (`PLATFORM_INPUT_MILESTONE_STATE.md:296-297`).
- **What that means:** two typical commits in one field come to about 5.4 ms, inside one field. The real risk is the long first stop after idle. Whether that stop is per card or per file is unsourced.
- **Why it blocks:** this is a Family A miss and a B-i miss, and Francesco's "a" was given on a misstated cost.
- **Fix:**
  - restate the cost from A3 and the board readings everywhere it appears, and in R-XD-PERSIST (spec :238);
  - put the corrected cost in `ratifica.txt` and ask him to confirm W1 at ratification;
  - leave `risposte.md` as it stands, since it is a verbatim record.

**B-2. Citations that do not carry their claim.**
- `adr:153` cites "check_input_integration.sh's call-text match". That file never contains `guest_run_kickstart`. The checks that do are check_component_observation.sh (19), check_cores_board_structure.sh (9), check_input_boundary.sh (2) and check_board_hash.sh (1).
- `adr:113` and `gate0_research.md:339` cite `board_compare.sh:31-33`, but the quoted R0542 sentence is at `:35-38`.
- **Fix:** correct both, then sweep the anchors again.

## CONDITIONS

- **C-1. A swap aimed at DF1 overwrites DF0's menu state.**
  - **Where:** `ks_swap_boundary` always calls `am_disk_select_set_current` and sets `g_df0_drive` (`main.c:3026-3030`). The busy refusal restores `current` to the incoming name (`:2921`). `ks_dm_apply` writes `g_df0_drive` (`:3099`, `:3102`).
  - **Effect:** this breaks ADR-0086 D7.6's invariant.
  - **Fix:**
    - for a target drive of 1 or above, write neither `current` nor `g_df0_drive`;
    - on a DF0 busy refusal during another drive's countdown, restore `prev`;
    - never pass a DF1 outcome to `ks_dm_apply`;
    - add T-SWAP-XD cases, with one mutant each.
- **C-2. The catalogue lookup cited does not exist.**
  - **Where:** spec 6.1(a) names `am_disk_select_find`, which is not in `am_disk_select.h:87-131`, while the Scope and spec 10 say am_disk_select is untouched. D5.2 cites `main.c:2110`, which moves `current`.
  - **Fix:** write a loop in main.c over `s->count` and `s->name[]`, as `ks_dm_entry` reads them. Otherwise, declare the change and amend the Scope and spec 10.
- **C-3. DF0's power-on load failure skips DF1-DF3.**
  - **Where:** the failure returns at `main.c:2102`, and the insert refusal at `:2135-2138`.
  - **Fix:** decide whether DF1-DF3 load anyway or stay empty with a printed reason. State it in D5.2 and spec 6.1, and add a T-PON case.
- **C-4. Two checks are missing from the list of checks the change moves** (spec 11, ADR D11).
  - **check_rpi4_boot_image.sh:**
    - lines `447-485` count `am_disk_io_load(` and want 2; the power-on loop makes 3, so the default verify fails;
    - "read by exactly one call" and "written from exactly one place" must name the new routes;
    - a `_rec` spelling would evade the `am_storage_write_sectors(` grep.
  - **check_r0463_line_spelling.sh:** it pins exactly 25 storage codes and the fragment counts.
  - **Fix:** amend both where they live, with a mutant each.
- **C-5. Several mutants are assigned to tests that cannot kill them** (spec 13.11).
  - **X15 and X16:** T-W1 drives am_disk_io directly. Run the extracted ks_field tail (R0529's T-SEQ method), or move the mutants to check_xd_boot.sh.
  - **X17:** T-HASH's harness prints its own `[BM] df1`. Move X17 to check_board_hash.sh (10), amended.
  - **X6:** T-BOOT alone kills it.
  - **X22:** add a case where identify fails.
- **C-6. O3's rejection and the self-test composition.**
  - **Where:** `adr:152` rejects O3 partly on ADR-0020 D1, but the board already composes, shuts down and recomposes (`main.c:3605`, `:3706`; `guest.c:858`). D1 forbids setters, not a new machine lifetime. The reason that does carry is `guest.c:935-937`.
  - **Fix:**
    - restate the reason;
    - test on the host that the sequence init a500_pal, shutdown, init_with_profile df1-df3 composes a fresh machine (`am_machine.c:61-74`, `:935-967`).
- **C-7. A dropped alternative is not recorded (§7.5).**
  - **Where:** G0 4.3 proposed keeping the mailbox calls under `ks_storage_load`, which avoids the check_flip_mbox.sh and ADR-0084 D3.5 lines that R0568 edits. Gate 1 adds a new caller and gives no reason.
  - **Fix:**
    - record the alternative and the reason (likely that the name is pinned by R10 (r), check_rpi4_boot_image.sh (a), check_board_hash.sh (10) and the R0463 bite check);
    - amend ADR-0084 D3.5 with placed text, after ADR-0089's precedent, rather than annotating it.
- **C-8. The per-drive record is under-specified.**
  - **Where:**
    - D4.1 says the context keeps one path buffer, and also lists a composed path per record; spec 4.1 has `path[]` per record;
    - `med_lo`/`med_hi` (`am_storage_rpi4.c:92`, set per call) are unmentioned;
    - the CONV-SD8 words stay single, but every load resets them (`:799-801`), so a per-record `writeback_span_rec` cannot be coherent.
  - **Fix:**
    - path and `med_*` are per call;
    - drop the `_rec` write-back, which is unreached on the board (`main.c:2745-2756`; §6.5), or make CONV-SD8 per record;
    - settle the record-argument API now.
- **C-9. The ratification sheet is incomplete.** It must also list:
  - ADR-0059 A4, ADR-0070 A2 and ADR-0071 A1;
  - the annotations of ADR-0020, ADR-0068 A2, ADR-0084 D3.5 and ADR-0091 D2.4/D3.4;
  - the eight new register rows, including R-XD-SAMEFILE, owned by him;
  - the SD lines and `[XD]` printing before the Kickstart banner in an XD image;
  - that names in drives.txt are ASCII only;
  - the corrected W1 cost (B-1).

  Restate the costs of the alternatives for S2, W1 and H1, one line each.
- **C-10. DF0's stop duration.** `stop_start_us` is taken at `main.c:1999`, DF0's load receives it at `:2096`, and the load prints `stop=…us`. Spec 3.3 compiles that first part out without saying which start time DF0 receives. State it, and say that the printed value changes meaning.

## NOTES

- **N-1.** `r0568-gate0` is now at `aed77d0c`; the drafts cite `d963011e`. The difference is CMakeLists +2/-2, covered by D13.3's re-check.
- **N-2.** Mark R-XD-BOOTORDER's new trigger (`state file :87`) as proposed until he ratifies it.
- **N-3.** D2.4's grammar leaves these points open: the separator after `external`; a last line with no LF; a UTF-8 BOM; names with leading blanks. State them or accept them.
- **N-4.** Spec 8.2 should parse both `[XD]` forms, with a selftest case.
- **N-5.** An XD capture with `absent` is replayed by refexport_xd. Say why that is acceptable: R0570's DF0-profile equality.
- **N-6.** R-XD-BOOTTIME should cover the DF1-DF3 power-on loads, about 0.7 s each (ADR-0071 E1).
- **N-7.** Add an Amends/Annotates table and a short list of P3's obligations.
- **N-8.** D3.1: `guest_set_machine_profile` is a stage setter called before composition, not the machine setter that ADR-0091 D2.4 and ADR-0020 D1 exclude.
- **N-9.** `gate0_sintesi.txt` differs from the questions actually put. Mark it superseded; `risposte.md` is the binding record.
- **N-10.** The gesture's identify is a card stop inside the [prime, t = 60 s] window (ADR-0059 D3.3), not counted by `g_d8_window_swaps`. State it.
- **N-11.** Spec 1.3's refusal makes `hotloop_r0570.sh` (DISABLED) fail at configure unless the menu is off. Record it.
- **N-12.** AMINDS_USB_HOST combined with AM_EXT_DRIVES is neither refused nor analysed. Carry it to P3.

## Checks that passed

- **The ADR form:** a new ADR-0092 is right, and 0092 is free on every branch.
- **O1's soundness:**
  - the composition is at `guest.c:858`;
  - the wait hooks are installed on both paths before the KICKSTART block;
  - `fc_start` comes after every mailbox call;
  - the cores start after the composition;
  - the profile does not change the layout;
  - the inserts sit between the reset and the first step.
- **The storage record finding** (`am_storage_rpi4.c:796-806`, `:917-960`).
- **FatFs:** the long-name compare is case-insensitive, `sclust`, CP437, and `clusters[0]` equals `sclust`.
- **Memory:** the per-drive figures match R0569's ELF map, and the .bss bound is restated correctly. The map is flat.
- **The countdown unit** is unchanged under S1 a, and S2's check runs before any eject.
- **Logs:** board_compare's `-m1 '^\[BM\] medium_id='` does not match `[BM] df<K>`. refexport_xd shares the build identity, and the profile names match `refexport.c:466-469`.
- **The R0568 overlap:** the two releases are disjoint in main.c and guest.c; the shared check_flip_mbox.sh lines are confirmed; R0568 lands first.
- **X1's options:** they are complete and neutral, and (a) keeps ADR-0086 intact.
- **Scanline determinism (§4.4):** holds.
- **The default:** everything is behind the option, and the identity method is sound.
- **The R0570 corrections** are dated notes.
- **Opus at Gates 2-3** is warranted.
- **The research families** hold, apart from B-1.
- **The acceptance tests** can be decided on the host, apart from K1's board half, which is declared for P3.

## Not verified

- No build or run: the figures, counts and kills are read from the text only.
- That `risposte.md` matches the dialog.
- The FatFs known-problems page.
- The board.
- R0568's final text.
- That `am_machine_init_with_profile` after a shutdown resets every external drive.
