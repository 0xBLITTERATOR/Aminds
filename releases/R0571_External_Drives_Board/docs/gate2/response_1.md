R0571 Gate 2 attempt 1 - the response: every finding of docs/gate2/blind_review_1.md (commit 8cdd68b1) disposed by id

Date: 2026-11-24. Branch r0571-gate0. Written on Opus 5.5 (claude-opus-5-5), the model the subagent was given (Gate 1 rework; rule 13
names Sonnet for Gate 1: a recorded rule-14 deviation). Texts only: no src/ change, no build, no run.
Revised: docs/adr_0092_draft.txt (revision 2), specs/external_drives_board.txt (revision 2), R0571_External_Drives_Board.md,
docs/gate0_research.md (dated notes), docs/gate0_sintesi.txt (superseded note), docs/gate0/risposte.md (a dated note below his answers,
his answers untouched), docs/gate1/ratifica.txt (rewritten), EXTERNAL_DRIVES_MILESTONE_STATE.md (the P2 row; R-XD-BOOTORDER's trigger).
Every anchor below re-read at the branch head (main.c, check scripts at f7e2a83e; r0568-gate0 at aed77d0c).

Disposition key: ACCEPTED (applied as the finding says), ACCEPTED-MODIFIED (applied, with the difference stated), PUT TO HIM (the
decision is his; presented in ratifica.txt).

======================================================================
BLOCKING
======================================================================

B-1  ACCEPTED, and W1 PUT TO HIM again for confirmation.
     Verified: ADR-0059 A3.2 (1) makes write-through write by LBA, "no mount, no open, no FAT, no directory, no print, no hash"
     (docs/adr/0059-sd-storage-path.md, A3.2); the board readings at PLATFORM_INPUT_MILESTONE_STATE.md:296 (R0482's second sitting,
     2026-09-23: "wt_first_stop_us=181042 (was 333,018), wt_long_stops=4 (181 ms, two unrecorded, 50,682 us), every later commit
     2,677-2,727 us") and :297 (the first sitting: "wt_max_stop_us=333018 ... every later commit stayed under one field"), and the
     row after it ("The 333 ms is the card's: the first program cycle after ~80 s of idle"). A2-W4's 35 ms measured the pre-A3 path.
     The corrected cost, used everywhere: two commits in one field, each after a recent commit, about 2 x 2.7 = 5.4 ms, inside one
     field, absorbed by the governor without a re-anchor (A3.2 (4)); the risk is the FIRST commit after the card has been idle, measured
     at 181-333 ms (and 50,682 us once). Whether that long stop belongs to the card (one per idle period, whichever file) or to each file
     written first after idle is UNSOURCED: no reading separates them, and with one drive they cannot be told apart. So with two drives
     first written in the same field after idle, the stop is 181-333 ms if it is the card's and up to about twice that if it is each
     file's.
     Applied: ADR-0092 D6.2 and Consequences; spec 7.1 and section 14 (R-XD-PERSIST restated); Release Document K3; gate0_research.md
     5.5 and W1 (dated notes, the original text kept); ratifica.txt section 2 (W1 re-presented, both options with corrected costs).
     risposte.md: left verbatim; a dated note below his answers records that the W1 option text misstated the cost.

B-2  ACCEPTED.
     (1) "check_input_integration.sh's call-text match" (ADR draft 1, Alternatives): grep confirms 0 occurrences of guest_run_kickstart
     there. The checks that match it: check_component_observation.sh (19), check_cores_board_structure.sh (9), check_input_boundary.sh
     (2), check_board_hash.sh (1) (grep -c at the head). The alternative now cites those.
     (2) board_compare.sh's R0542 sentence ("every earlier capture takes no new step and prints exactly what it printed") is at :35-38,
     not :31-33: corrected in the ADR (D8.4) and in gate0_research.md 6.2 (dated note).
     Anchors swept again in the revised texts (main.c, guest.c, am_storage_rpi4.c, the check scripts, board_compare.sh, refexport.c).

======================================================================
CONDITIONS
======================================================================

C-1  ACCEPTED. Verified: ks_swap_boundary writes am_disk_select_set_current and g_df0_drive unconditionally (main.c:3026-3030);
     ks_disk_swap's busy branch restores `current` to the pending name (:2921); ks_dm_apply writes g_df0_drive (:3099, :3102).
     Applied (ADR-0092 D7.1a, spec 7.2): under AM_EXT_DRIVES, a swap whose target is DF1-DF3 writes neither `current` nor g_df0_drive,
     at the arm, at the insert or at a refusal; its outcome is never passed to ks_dm_apply; the busy branch makes ADR-0071 D6's restore
     only when the pending target is DF0, and when another drive's countdown runs a DF0 request is refused and `current` is restored to
     `prev` by the gesture's block. T-SWAP-XD gains the cases; mutants X23 (DF1 insert writes current), X24 (DF1 insert writes
     g_df0_drive), X25 (DF0 busy refusal during DF1's countdown restores the DF1 name), X26 (a DF1 outcome passed to ks_dm_apply).

C-2  ACCEPTED (the first fix). am_disk_select.h:87-131 has no find; the Scope keeps am_disk_select untouched. The power-on lookup is a
     loop in main.c over s->count and s->name[], read as ks_dm_entry reads them (main.c:3123), exact bytes, `current` not moved
     (spec 6.1 (a)). D5.2 no longer cites main.c:2110 as the model.

C-3  PUT TO HIM (ratifica.txt section 4). The texts do not settle it: B2 b says only "DF0 resta com'è oggi; per DF1-DF3 si può indicare
     un ADF all'accensione"; today a failed DF0 load or a refused DF0 insert returns from ks_storage_load (main.c:2096-2102, :2134-2139).
     Options: (a) DF1-DF3 load anyway, each failure printed (Recommended: each drive's diskette is its own; a missing or bad DF0 file
     says nothing about DF1's; a card that does not initialise has already returned before any load, main.c:2049-2053); (b) DF1-DF3 stay
     empty, with a printed reason. Drafted as (a) with (b) stated; T-PON gains both cases (DF0's load fails, DF0's insert is refused),
     mutant X27 (the loop skipped after a DF0 failure).

C-4  ACCEPTED. Added to ADR D11 and spec 11:
     - tools/check_rpi4_boot_image.sh's two route clauses (:442-485): the read route ("am_storage_load( ... want 1 and 1;
       am_disk_io_load ... want 2 and 1") and the write route ("am_storage_write_sectors ... 1 and 1; am_disk_io_persist 1"); amended
       to name the XD routes (ks_card_load_u / ks_card_write_u, the _rec entries, the power-on loop's am_disk_io_load, the per-unit
       persist) in the XD view and to count the `_rec` spellings in both views, so a `_rec` call cannot evade the grep; the default
       view's counts unchanged. Mutants X28 (a second read route), X29 (a `_rec` write outside ks_card_write_u).
     - tools/check_r0463_line_spelling.sh: its 25 storage codes and fragment counts; amended where it lives for the codes and fragments
       am_storage_read_config and am_storage_identify add (spec 2.2, 4.3); mutant X30 (a code re-spelled).

C-5  ACCEPTED. X15 and X16 move to T-W1 run on the extracted ks_field tail (R0529's T-SEQ extraction method), not on am_disk_io alone;
     X17 moves to check_board_hash.sh (10), amended to require the `[BM] df<K>` emission after a successful insert in main.c's text;
     X6 is assigned to T-BOOT alone; X22 gets its case (identify fails) in T-SWAP-XD. Spec 13.11 rewritten with each mutant's killer.

C-6  ACCEPTED. O3's rejection now rests on the reason that carries: guest.c:935-937 (after a successful am_machine_cores_start the stage
     never calls am_machine_shutdown) with the cores started before on_start (guest.c:940); ADR-0020 D1 forbids setters, not a new
     machine lifetime, and the board already composes, shuts down and recomposes (main.c:3605, :3706; guest.c:858). Because O1 itself
     relies on that sequence (the self-test's a500_pal, its shutdown, then guest.c's init_with_profile), a host test is added: T-LIFE,
     init a500_pal, shutdown, init_with_profile with each XD object: the machine is the same, byte for byte over its hashed state and
     the ext[] units, as a fresh init with that object (am_machine.c:61-74, :935-967); mutant X31 (a shutdown that leaves ext[] wired).
     This also answers the review's "not verified" item on ext[] after a shutdown.

C-7  ACCEPTED. Recorded under Alternatives: keeping the boot stop's mailbox calls under the name ks_storage_load (G0 4.3's proposal),
     which would avoid R0568's check_flip_mbox.sh lines and ADR-0084 D3.5. Not taken because that name is pinned WITH its signature
     (am_machine_t *m) and its contents by check_component_observation.sh R10 (r) (its order list), tools/check_rpi4_boot_image.sh (a)
     (called in ks_on_start before gov_prime), check_board_hash.sh (10) (fbody '^static void ks_storage_load\(am_machine_t \*m\)' and
     its two inserts) and R0463's bite check (`ks_storage_load((am_machine_t *)ctx);` in ks_on_start); the pre-composition half has no
     machine, so it would need another signature or a second definition of the same name, and either breaks those pins; the new caller
     costs one token appended to each of two lines R0568 rewrites. ADR-0084 D3.5 is now AMENDED with placed text, after ADR-0089's
     precedent (docs/adr/0084-flip-core.md:133), not annotated (ADR-0092 Amends table).

C-8  ACCEPTED. The record holds exactly: sectors[], n_sectors, clusters[], n_clusters, dir_sect, have_dir_sect, cluster_bytes, loaded.
     The path buffer and med_lo/med_hi stay single, set by each call (am_storage_rpi4.c:92, :786-791, :803, :824). The `_rec` write-back
     span is DROPPED: the whole-image and span write-backs are unreached from the Kickstart image (main.c:2745-2756) and stay rec 0's
     (Smallest Correct Change, §6.5); the CONV-SD8 words stay single and are reset only by a load into rec 0, so a load into DF1-DF3
     never disturbs them. The API is settled: am_storage_load_rec(bd, env, rec, name, medium, t0) and am_storage_write_sectors_rec(bd,
     rec, medium, first, count), rec 0..3; the unit-less entries are rec 0 (no current-record word).

C-9  ACCEPTED. ratifica.txt now lists, as what he ratifies: ADR-0092; ADR-0059 A4, ADR-0070 A2, ADR-0071 A1, ADR-0084 D3.5's
     amendment; the annotations of ADR-0020, ADR-0068 A2, ADR-0091 D2.4 and D3.4; the new register rows with their owners (R-XD-SAMEFILE
     his); that an XD image prints the SD lines and the `[XD]` line before the Kickstart banner; that names in drives.txt are ASCII only;
     the corrected W1 cost; one line each for the costs of S2, W1 and H1's alternatives.

C-10 ACCEPTED. Under AM_EXT_DRIVES ks_storage_load takes its own stop_start_us at its first statement (where :1995 takes it today), so
     DF0's load receives that time and its printed `stop=...us` covers the catalogue and the load only; the read-backs, the dump and the
     SD's initialisation are timed and printed by the boot stop. The printed value changes meaning in XD images, stated in ADR D3.3 and
     spec 3.3.

======================================================================
NOTES
======================================================================

N-1  ACCEPTED. R0568 cited at aed77d0c (CMakeLists +2/-2 against d963011e, verified by the reviewer); D13.3's re-check covers any later
     move.
N-2  ACCEPTED. R-XD-BOOTORDER's new owner and trigger marked "proposed, until his ratification" in the state file.
N-3  ACCEPTED, stated in D2.4: one or more blanks separate `external` from N and `dfK` from NAME; a last line without LF is a line (was
     stated); a UTF-8 byte order mark (EF BB BF) is refused as R-ASCII at line 1; a NAME cannot begin with a blank (the blanks after
     `dfK` are the separator), so such a file cannot be named [INF: none on his card's list, which is the catalogue the boot prints].
N-4  ACCEPTED. Spec 8.2 parses both `[XD] drives.txt:` forms (the accepted form with profile=, and the refused form ending
     "- profile a500_pal"); a selftest case for each.
N-5  ACCEPTED. An XD capture whose line reads `absent` (or any refusal) is replayed by refexport_xd --machine-profile a500_pal;
     acceptable because R0570 proved the XD build's DF0 profile equal to the default library at every barrier and in its bus trace
     (R0570 spec 12.2-12.4, gate4_record.md items 1-2), stated in D8.4.
N-6  ACCEPTED-MODIFIED. R-XD-BOOTTIME now covers the DF1-DF3 power-on loads, 0.71-0.82 s each (ADR-0086 D7.3's "The load's stop
     (0.71-0.82 s)"; ADR-0071 D3 (5) "the 0.71 s stop"; R-IC-DISKSTOP's 0.82 s): up to about 2.5 s more at boot with three named. The
     difference: the review cited ADR-0071 E1 for the figure; E1 is an erratum about T-DIFF-Z's list, the figure is D3 (5)'s.
N-7  ACCEPTED. ADR-0092 gains an Amends / Annotates table and a list of P3's obligations.
N-8  ACCEPTED. D3.1 states that guest_set_machine_profile is a stage setter, called once before the composition and read only by it;
     it is not a setter of the profile object or of the machine, which ADR-0020 D1 and ADR-0091 D2.4 exclude.
N-9  ACCEPTED. gate0_sintesi.txt carries a dated note at its top: superseded, docs/gate0/risposte.md is the binding record of the
     questions as put and his answers.
N-10 ACCEPTED. Stated in D7.4: the gesture's identify (S2 a) is a card stop at the gesture's boundary, which can fall inside the
     [prime, t = 60 s] window (ADR-0059 D3.3, A2.3 (7)); it is not counted by g_d8_window_swaps, which counts taken requests (ADR-0071 D8,
     as annotated by ADR-0086); its length is an open and a close, unmeasured, and the governor re-anchors if it reaches one field.
N-11 ACCEPTED. Recorded in spec 9.3: with 1.3's refusal, R0570's hotloop_r0570.sh (disabled since R0570's freeze) fails at configure
     unless it passes -DAMINDS_DISK_MENU=OFF; hotloop_r0571.sh passes it in both builds.
N-12 ACCEPTED. AMINDS_USB_HOST with AMINDS_EXT_DRIVES is neither refused nor analysed here: carried to P3 as register row R-XD-USBXD
     (owner P3; trigger: the first image carrying both, which is P3's shipped image once Native USB's host ships).

======================================================================
WHAT CHANGED THAT HE HAS TO SEE
======================================================================
W1's cost (B-1): re-confirmation asked. C-3: a new question. X1: unchanged. Everything else is applied in the texts and listed for the
ratification.
