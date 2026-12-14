#!/usr/bin/env bash
#
# R0541 (specs/denise_core1_host.md 7.2 (a), check CS7; ADR-0080 D2.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i
# gruppi.") - WITH AM_CORES UNDEFINED, src/machine AND include/aminds PREPROCESS TO THE POST-DELETION TEXT. For every src/machine/*.c, and
# for every include/aminds/*.h through a one-line includer, `gcc -std=c17 -E -P -I include` at the base (Gate 3 commit 1, 09558f1d: the
# release base is the wrong comparison because removing am_line_profile.h's include changes the preprocessed text, N9) and in the tree
# checked are byte-identical after removing blank lines; a file that is new in the tree (am_cores.c, am_cores.h) preprocesses to nothing.
# With --objects also 7.2 (b): every src/machine object compiled -std=c17 -O2 -g0 -ffile-prefix-map at the base and in the tree, sha256 equal.
# The tree checked is the working tree (tracked and untracked files under src/machine and include/aminds).
# Usage: bash off_preprocessed_identity.sh [--objects] [repo-root]
set -u
OBJ=0; [ "${1:-}" = "--objects" ] && { OBJ=1; shift; }
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
BASE=09558f1d
CC="${CC:-gcc}"
FAIL=0; N=0
X="$(mktemp -d "${TMPDIR:-/tmp}/r0541_offpp.XXXXXX")"
trap 'rm -rf "${X}"' EXIT
mkdir -p "${X}/base" "${X}/new"
git -C "${ROOT}" archive "${BASE}" -- src/machine include | tar -x -C "${X}/base" || { echo "  [FAIL] cannot extract ${BASE}"; exit 1; }
# [R0549 / ADR-0036 Amendment A3 (decisions of Francesco 2026-11-01): a ratified correction changed src/machine/am_chipset.c (blt_tick's claim,
# with three comment annotations; the header gained comments only, which -E removes). Amended where it lives: the base is 09558f1d PLUS
# R0549's declared hunk, applied strictly (git apply, exact context) before the comparison - so the pin still holds every other byte of the
# OFF preprocessing to 09558f1d's, and a later change to am_chipset.c still fails here until it is declared. Was: 09558f1d alone.]
R0549_DECL="${ROOT}/releases/R0549_Blitter_Idle_Correction/tests/host/declared/src__machine__am_chipset.c.patch"
( cd "${X}/base" && git apply "${R0549_DECL}" ) || { echo "  [FAIL] R0549's declared hunk does not apply to ${BASE}"; exit 1; }
# [R0551 / ADR-0037 Amendment A1 (RATIFIED by Francesco 2026-11-02, "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì"): a ratified correction changed
# src/machine/am_denise.c (den_load_words, den_shift_cck, the self-test oracle, the quiescence predicate, the reset) and
# include/aminds/am_denise.h (am_den_dl_t; den_hist[6] replaced in place by den_dl). Amended where it lives: R0551's declared hunks, cut
# against 09558f1d's text of the two files (their OFF-visible parts: the cores layout did not exist there), are applied strictly after
# R0549's - so every other byte of the OFF preprocessing is still held to 09558f1d's, and a later change to either file still fails here
# until it is declared. Was: 09558f1d plus R0549's declared hunk.]
for R0551_DECL in "${ROOT}"/releases/R0551_Scroll_Delayed_Load/tests/host/declared/src__machine__am_denise.c.patch \
                  "${ROOT}"/releases/R0551_Scroll_Delayed_Load/tests/host/declared/include__aminds__am_denise.h.patch; do
    ( cd "${X}/base" && git apply "${R0551_DECL}" ) || { echo "  [FAIL] R0551's declared hunk ${R0551_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0553 / ADR-0042 Amendment A1 (RATIFIED by Francesco 2026-11-08, "R0553 A1: ratifico"): a ratified amendment changed
# src/machine/am_denise.c (the sprite predicate D1-A1, the collision walk A1.3, the comparator's switch under AM_DENISE_SPRQ_SELFTEST,
# comments). Amended where it lives: R0553's declared hunk, cut against 09558f1d's text plus R0549's and R0551's hunks, is applied strictly
# after them - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's and
# R0551's declared hunks.]
R0553_DECL="${ROOT}/releases/R0553_Denise_Replay/tests/host/declared/src__machine__am_denise.c.patch"
( cd "${X}/base" && git apply "${R0553_DECL}" ) || { echo "  [FAIL] R0553's declared hunk does not apply to ${BASE}"; exit 1; }
# [R0556 / ADR-0036 Amendment A4 and ADR-0026/ADR-0037 Amendments A2 (RATIFIED by Francesco 2026-11-08, "R0556: R1 a, R2 a, R3 a, R4 a, R5 a,
# R6 a»"): ratified corrections changed src/machine/am_chipset.c (blt_line_pixel's end and its comments; bpl_tick's remap and comment;
# am_ep_bpl_class's gate) and src/machine/am_denise.c (den_cpath's EHB, the shown mask, the two self-test copies). Amended where it lives:
# R0556's declared hunks, cut against 09558f1d's text plus R0549's, R0551's and R0553's hunks, are applied strictly after them - every other
# byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's and R0553's declared hunks.]
for R0556_DECL in "${ROOT}"/releases/R0556_Spooky_Missing_Pictures/tests/host/declared/src__machine__am_chipset.c.patch \
                  "${ROOT}"/releases/R0556_Spooky_Missing_Pictures/tests/host/declared/src__machine__am_denise.c.patch; do
    ( cd "${X}/base" && git apply "${R0556_DECL}" ) || { echo "  [FAIL] R0556's declared hunk ${R0556_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0555 / ADR-0085 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"), D2.1-D2.2, D4.1, D4.7: ratified changes
# made OFF-visible edits - the boundary merge removed from src/machine/am_machine.c and the deferred boundary's replay kept, the read's
# merge am_bus_clx_read_sync in src/machine/am_bus.c (declared in include/aminds/am_bus.h) and its call in src/machine/am_memory.c, and the
# log's 1,024 rows and new words in include/aminds/am_present.h. Amended where it lives: R0555's declared hunks, cut against 09558f1d's text
# plus R0549's, R0551's, R0553's and R0556's hunks (their OFF-visible parts: the cores drain is AM_CORES code), are applied strictly after
# them - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's,
# R0553's and R0556's declared hunks.]
for R0555_DECL in "${ROOT}"/releases/R0555_Spooky_Real_Time/tests/host/declared/include__aminds__am_present.h.patch \
                  "${ROOT}"/releases/R0555_Spooky_Real_Time/tests/host/declared/include__aminds__am_bus.h.patch \
                  "${ROOT}"/releases/R0555_Spooky_Real_Time/tests/host/declared/src__machine__am_bus.c.patch \
                  "${ROOT}"/releases/R0555_Spooky_Real_Time/tests/host/declared/src__machine__am_machine.c.patch \
                  "${ROOT}"/releases/R0555_Spooky_Real_Time/tests/host/declared/src__machine__am_memory.c.patch; do
    ( cd "${X}/base" && git apply "${R0555_DECL}" ) || { echo "  [FAIL] R0555's declared hunk ${R0555_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0557 / ADR-0028 Amendment A1 (RATIFIED by Francesco 2026-11-10, "R0557: S1a a, S1b a, S1c a, S2 a, S3" then "S3 b"): a ratified correction
# changed src/machine/am_chipset.c (the control-line constants and the early return in spr_tick, with the comment sweep). Amended where it
# lives: R0557's declared hunk, cut against 09558f1d's text plus every earlier declared hunk, is applied strictly after them - every other
# byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's, R0553's, R0556's and
# R0555's declared hunks.]
R0557_DECL="${ROOT}/releases/R0557_Spooky_Artefacts/tests/host/declared/src__machine__am_chipset.c.patch"
( cd "${X}/base" && git apply "${R0557_DECL}" ) || { echo "  [FAIL] R0557's declared hunk does not apply to ${BASE}"; exit 1; }
# [R0559 / ADR-0041 Amendment A1 (RATIFIED by Francesco 2026-11-15, "R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"): a ratified
# amendment changed src/machine/am_chipset.c (the deferred audio countdown: aud_lazy_pay, the accessor, aud_tick's skip and horizon, the
# payments at the AUDx case and the DMACON clause, the reset lines, the field's rename, comments), src/machine/am_machine.c (the barrier hash
# through the accessor, am_chipset_state_equal's ranges, the exclusion table) and include/aminds/am_chipset.h (the rename, the two fields at the
# struct's end, the accessor's declaration). Amended where it lives: R0559's declared hunks, cut against 09558f1d's text plus every earlier
# declared hunk (by applying the release's own diff to that sequence and taking git diff --no-index), are applied strictly after them - every
# other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's, R0553's, R0556's,
# R0555's and R0557's declared hunks.]
for R0559_DECL in "${ROOT}"/releases/R0559_Lazy_Audio/tests/host/declared/include__aminds__am_chipset.h.patch \
                  "${ROOT}"/releases/R0559_Lazy_Audio/tests/host/declared/src__machine__am_chipset.c.patch \
                  "${ROOT}"/releases/R0559_Lazy_Audio/tests/host/declared/src__machine__am_machine.c.patch; do
    ( cd "${X}/base" && git apply "${R0559_DECL}" ) || { echo "  [FAIL] R0559's declared hunk ${R0559_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0562 proposal A / ADR-0066 Amendment A2 (RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"): bus_rec_close takes the bus and computes the record's two digests only while a line is attached,
# else seals the record through am_den_record_seal (declared in include/aminds/am_denise.h, defined in src/machine/am_denise.c); the two callers pass the bus. Amended where it lives: R0562's
# declared hunks (releases/R0562_Core0_HAL/tests/host/declared/), cut against 09558f1d's text plus every earlier declared hunk (the OFF-visible parts: the AM_CORES comment rewordings are
# not in the base), are applied strictly last - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's, R0553's,
# R0556's, R0555's, R0557's and R0559's declared hunks.]
for R0562_DECL in "${ROOT}"/releases/R0562_Core0_HAL/tests/host/declared/include__aminds__am_denise.h.patch \
                  "${ROOT}"/releases/R0562_Core0_HAL/tests/host/declared/src__machine__am_denise.c.patch \
                  "${ROOT}"/releases/R0562_Core0_HAL/tests/host/declared/src__machine__am_bus.c.patch; do
    ( cd "${X}/base" && git apply "${R0562_DECL}" ) || { echo "  [FAIL] R0562's declared hunk ${R0562_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0564 / ADR-0086 and its Amendment A1 (RATIFIED by Francesco 2026-11-17 and 2026-11-18, "a: ratifico (Recommended)"), D1 and D2: the packet contract's host type
# (include/aminds/am_packet.h: AM_PKT_HOST, its bound, AM_PKT_HOST_MENU), the bridge's fourth sink and its two counters (am_input_bridge.h) and the port's two new
# functions (am_input_port.h) - a ratified decision changed include/aminds; src/machine is untouched. Amended where it lives: R0564's declared hunks
# (releases/R0564_Disk_Menu/tests/host/declared/), cut against debbe2be's text of the three headers, which is 09558f1d's (no earlier declared hunk touches them),
# are applied strictly last - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's,
# R0553's, R0556's, R0555's, R0557's, R0559's and R0562's declared hunks.]
for R0564_DECL in "${ROOT}"/releases/R0564_Disk_Menu/tests/host/declared/include__aminds__am_packet.h.patch \
                  "${ROOT}"/releases/R0564_Disk_Menu/tests/host/declared/include__aminds__am_input_bridge.h.patch \
                  "${ROOT}"/releases/R0564_Disk_Menu/tests/host/declared/include__aminds__am_input_port.h.patch; do
    ( cd "${X}/base" && git apply "${R0564_DECL}" ) || { echo "  [FAIL] R0564's declared hunk ${R0564_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0563 / ADR-0023 Amendment A2 (RATIFIED by Francesco 2026-11-18, "ratifico, tutte a (Recommended)"): a ratified Reference correction, made in
# the machine too, changed six files OFF-visibly - src/machine/am_chipset.c (ipl_level_of, ipl_note_write, am_chipset_ipl_at, am_chipset_ipl_polled,
# the three note sites, the tick's ipl_clock stamp, the reset), src/machine/am_bus.c (the request CCK, the reset), src/machine/am_machine.c (the
# poll's sample, the step-end stamps, the barrier hash's nine fields), include/aminds/am_chipset.h (the constant, seven fields after clx_merged,
# two declarations, the comment), include/aminds/am_bus.h (two fields) and include/aminds/am_machine.h (the comment). Amended where it lives:
# R0563's declared hunks (releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/), cut against 09558f1d's text plus every earlier declared
# hunk by applying the release's own edit script to that sequence and taking git diff --no-index, are applied strictly last - every other byte
# is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's, R0553's, R0556's, R0555's,
# R0557's, R0559's and R0562's declared hunks.]
for R0563_DECL in "${ROOT}"/releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/include__aminds__am_bus.h.patch \
                  "${ROOT}"/releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/include__aminds__am_chipset.h.patch \
                  "${ROOT}"/releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/include__aminds__am_machine.h.patch \
                  "${ROOT}"/releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/src__machine__am_bus.c.patch \
                  "${ROOT}"/releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/src__machine__am_chipset.c.patch \
                  "${ROOT}"/releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/src__machine__am_machine.c.patch; do
    ( cd "${X}/base" && git apply "${R0563_DECL}" ) || { echo "  [FAIL] R0563's declared hunk ${R0563_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0563 on main after R0564 (2026-11-21, R0563 Gate 3 on ADR-0023 Amendment A3): R0564 froze and merged first, so on main its hunks (the three
# input headers) are the ninth layer and R0563's (the six machine files) the tenth, applied strictly last. The files are disjoint, so neither set
# depends on the other's order. R0563's "Was:" list, written on its own base, did not name R0564's hunks; on main the list is 09558f1d plus
# R0549's ... R0562's and R0564's declared hunks. The method is the stack's (stack-r0563-r0564, 85780abe), the order is reversed.]
# [R0565 (ADR-0031 A3, ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 / ADR-0025 A1, RATIFIED by Francesco 2026-11-22):
# the seven games corrections, made in the machine as in the Reference, changed fourteen files OFF-visibly (seven units of src/machine and seven
# headers). Amended where it lives: R0565's declared hunks (releases/R0565_Games_Corrections/tests/host/declared/), cut against 09558f1d's text
# plus every earlier declared hunk by applying the release's own edit script to that sequence and taking git diff --no-index (R0563's method),
# are applied strictly last - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus
# R0549's ... R0562's, R0564's and R0563's declared hunks.]
for R0565_DECL in "${ROOT}"/releases/R0565_Games_Corrections/tests/host/declared/src__machine__*.patch "${ROOT}"/releases/R0565_Games_Corrections/tests/host/declared/include__aminds__*.patch; do
    ( cd "${X}/base" && git apply "${R0565_DECL}" ) || { echo "  [FAIL] R0565's declared hunk ${R0565_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0580 (ADR-0037 A3, ADR-0038 A1, ADR-0054 A2, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"): the right edge changed
# src/machine/am_denise.c (den_tick's window, den_sprites' match on the counter c, den_quiet_run's closed form, the BPL1DAT load setting the
# gate, the reset) and include/aminds/am_denise.h (AM_DEN_PICTURE_END_P; the four bytes in the plain layout's tail padding). Amended where it
# lives: R0580's declared hunks (releases/R0580_Right_Edge/tests/host/declared/), cut against 09558f1d's text plus every earlier declared hunk
# (the OFF-visible parts: the AM_CORES layout's four bytes are not in the base) by applying the release's own edit to that sequence and taking
# the diff (R0563's method), are applied strictly last - every other byte is still held, and a later change still fails here until it is
# declared. Was: 09558f1d plus R0549's ... R0562's, R0564's, R0563's and R0565's declared hunks.
# R0580 Gate 3 round 2 (specs/right_edge.txt revision 5.3, RE-L.5; his "ok a alleggerisci", 2026-12-05): the am_denise.c hunk recut by the same
# method with round 2's edit (den_tick's window span, two scalar words since F-R2-9, and period pairs; den_apply_entry's fourth parameter, the
# span's end; the span in den_replay_range, am_denise_replay and am_denise_continue) - the same file, the same place in the sequence.]
for R0580_DECL in "${ROOT}"/releases/R0580_Right_Edge/tests/host/declared/src__machine__am_denise.c.patch \
                  "${ROOT}"/releases/R0580_Right_Edge/tests/host/declared/include__aminds__am_denise.h.patch; do
    ( cd "${X}/base" && git apply "${R0580_DECL}" ) || { echo "  [FAIL] R0580's declared hunk ${R0580_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0561 / ADR-0022 Amendment A1 (RATIFIED by Francesco 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"): a ratified amendment changed
# include/aminds/am_chipset.h (the two fields after R0559's, the cap, the three entries), include/aminds/am_cia.h (am_cia_advance,
# am_cia_horizon), src/machine/am_chipset.c (the payment, the horizon, the entries, the tick's skip, the reset lines, the drive's pins through
# the exact view, the tail assertion restated), src/machine/am_cia.c (the two pure helpers), src/machine/am_machine.c (the barrier's exact
# CIAs, am_chipset_state_equal's split ranges and exact views, the exclusion table) and src/machine/am_memory.c (cia_for_cycle's index, the
# two entries). Amended where it lives: R0561's declared hunks, cut against 09558f1d's text plus every earlier declared hunk (R0559's
# included) by applying the release's own diff to that sequence and taking git diff --no-index, are applied strictly after them - every
# other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's, R0551's, R0553's,
# R0556's, R0555's, R0557's and R0559's declared hunks.
# R0561's rebase onto main (2026-12-07, releases/R0561_Lazy_CIA/docs/rebase_record.txt): the six hunks re-cut by the same method against
# 09558f1d plus every declared hunk main carries (R0549's ... R0565's and R0580's), and applied strictly after R0580's. Was: that sequence.]
for R0561_DECL in "${ROOT}"/releases/R0561_Lazy_CIA/tests/host/declared/include__aminds__am_chipset.h.patch \
                  "${ROOT}"/releases/R0561_Lazy_CIA/tests/host/declared/include__aminds__am_cia.h.patch \
                  "${ROOT}"/releases/R0561_Lazy_CIA/tests/host/declared/src__machine__am_chipset.c.patch \
                  "${ROOT}"/releases/R0561_Lazy_CIA/tests/host/declared/src__machine__am_cia.c.patch \
                  "${ROOT}"/releases/R0561_Lazy_CIA/tests/host/declared/src__machine__am_machine.c.patch \
                  "${ROOT}"/releases/R0561_Lazy_CIA/tests/host/declared/src__machine__am_memory.c.patch; do
    ( cd "${X}/base" && git apply "${R0561_DECL}" ) || { echo "  [FAIL] R0561's declared hunk ${R0561_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B, "a: assembly, forma B (Recommended)"; Amends row 16): the NEON kernels changed
# src/machine/am_denise.c (STEP 1 and STEP 2 of den_sprites moved verbatim into den_spr_step_scalar, called from den_sprites' #else branch; the kernel's call under
# #ifdef AM_SIMD_NEON) and src/machine/am_paula.c (the coefficient literals moved, unchanged, to the new private header src/machine/am_pa_coef.h and the tables written
# from its macros; the TAP branch's statements moved verbatim into pa_tap_scalar, called from its #else branch). With AM_CORES and AM_SIMD_NEON undefined both
# preprocess differently. Amended where it lives: R0583's declared hunks (releases/R0583_NEON_Paths/tests/host/declared/), cut against 09558f1d's text plus every
# earlier declared hunk by applying the release's own edit to that sequence and taking git diff --no-index (R0580's method; recut_declared_r0583.sh), am_pa_coef.h
# as a new-file patch (am_paula.c includes it unconditionally), applied strictly last - every other byte is still held, and a later change still fails here until it
# is declared. The two .S kernels and the two layout headers are not read by this script (no *.c, not in include/aminds). Was: 09558f1d plus R0549's ... R0565's
# and R0580's declared hunks. R0583's rebase onto main e53c8077 (R0561 frozen, 2026-12-08): applied strictly after R0561's; R0561's hunks touch
# no file R0583's touch, so R0583's apply unchanged.]
for R0583_DECL in "${ROOT}"/releases/R0583_NEON_Paths/tests/host/declared/src__machine__am_pa_coef.h.patch \
                  "${ROOT}"/releases/R0583_NEON_Paths/tests/host/declared/src__machine__am_denise.c.patch \
                  "${ROOT}"/releases/R0583_NEON_Paths/tests/host/declared/src__machine__am_paula.c.patch; do
    ( cd "${X}/base" && git apply "${R0583_DECL}" ) || { echo "  [FAIL] R0583's declared hunk ${R0583_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0584 (ADR-0061 A4, ADR-0016 A2, RATIFIED by Francesco 2026-12-10, "a: ratifico A4 (Recommended)", "a: approvo, con la lettura (Recommended)"): the motor latch's OR (src/machine/am_drive.c) and the CIA block's
# repeat (src/machine/am_memory.c: cia_fold, resolve_fold, resolve_cycle's fall-through, cia_for_cycle's early-out and fold) are always on, so both files preprocess differently with AM_CORES
# undefined. Amended where it lives: R0584's declared hunks (releases/R0584_Games_Campaign_Corrections/tests/host/declared/, cut by recut_declared_r0584.sh against 09558f1d's text plus every earlier
# declared hunk, R0583's method), applied strictly last - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's ... R0565's, R0580's,
# R0561's and R0583's declared hunks.]
for R0584_DECL in "${ROOT}"/releases/R0584_Games_Campaign_Corrections/tests/host/declared/src__machine__am_drive.c.patch \
                  "${ROOT}"/releases/R0584_Games_Campaign_Corrections/tests/host/declared/src__machine__am_memory.c.patch; do
    ( cd "${X}/base" && git apply "${R0584_DECL}" ) || { echo "  [FAIL] R0584's declared hunk ${R0584_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0585 (ADR-0027 A2, CC-50, RATIFIED by Francesco 2026-12-10, "a: ratifico A2 (Recommended)"): the SKIP_CMP block of cop_tick in src/machine/am_chipset.c (a taken SKIP does not step over a MOVE the Copper may
# not write) is always on, so the file preprocesses differently with AM_CORES undefined. Amended where it lives: R0585's declared hunk (releases/R0585_Copper_Skip_Halt/tests/host/declared/, cut by
# recut_declared_r0585.sh against 09558f1d's text plus every earlier declared hunk, R0584's included), applied strictly last - every other byte is still held, and a later change still fails here until it is
# declared. Was: 09558f1d plus R0549's ... R0583's and R0584's declared hunks.]
R0585_DECL="${ROOT}/releases/R0585_Copper_Skip_Halt/tests/host/declared/src__machine__am_chipset.c.patch"
( cd "${X}/base" && git apply "${R0585_DECL}" ) || { echo "  [FAIL] R0585's declared hunk does not apply to ${BASE}"; exit 1; }
# [R0586 (ADR-0035 A1, CC-51, RATIFIED by Francesco 2026-12-12, "a: ratifico (Recommended)"; JSR as WinUAE, "a: passo a WinUAE (Recommended)"): the 68000's two held words in
# src/machine/am_cpu.c, the three members in include/aminds/am_cpu.h and their hash line in src/machine/am_machine.c's line_barrier are always on, so the three files preprocess differently
# with AM_CORES undefined. Amended where it lives: R0586's declared hunks (releases/R0586_CPU_Prefetch_Queue/tests/host/declared/, cut by recut_declared_r0586.sh against 09558f1d's text
# plus every earlier declared hunk, R0585's included), applied strictly last - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d
# plus R0549's ... R0584's and R0585's declared hunks.]
# [R0586's return to Gate 3 (releases/R0586_CPU_Prefetch_Queue/docs/gate3_record.txt section 30): src/machine/am_memory.c joins R0586's layer - the even-address
# storage fast paths of am_memory_storage_read16 and am_memory_prefetch_read16 (the queue's peeks; no behaviour change), cut by the same script. Was the three files above.]
for R0586_DECL in "${ROOT}"/releases/R0586_CPU_Prefetch_Queue/tests/host/declared/include__aminds__am_cpu.h.patch \
                  "${ROOT}"/releases/R0586_CPU_Prefetch_Queue/tests/host/declared/src__machine__am_cpu.c.patch \
                  "${ROOT}"/releases/R0586_CPU_Prefetch_Queue/tests/host/declared/src__machine__am_machine.c.patch \
                  "${ROOT}"/releases/R0586_CPU_Prefetch_Queue/tests/host/declared/src__machine__am_memory.c.patch; do
    ( cd "${X}/base" && git apply "${R0586_DECL}" ) || { echo "  [FAIL] R0586's declared hunk ${R0586_DECL##*/} does not apply to ${BASE}"; exit 1; }
done
# [R0591 (ADR-0016 A3, CC-52, RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)", "a: tutto il blocco $DF (Recommended)"): the register bank's table row ($DF0000-$DFFFFF, was
# $DFF000-$DFFFFF) and the decode gate of custom_reg_for_cycle in src/machine/am_memory.c are always on, so the file preprocesses differently with AM_CORES undefined. Amended where it lives:
# R0591's declared hunk (releases/R0591_Custom_Mirror/tests/host/declared/, cut by recut_declared_r0591.sh against 09558f1d's text plus every earlier declared hunk, R0586's included),
# applied strictly last - every other byte is still held, and a later change still fails here until it is declared. Was: 09558f1d plus R0549's ... R0585's and R0586's declared hunks.]
R0591_DECL="${ROOT}/releases/R0591_Custom_Mirror/tests/host/declared/src__machine__am_memory.c.patch"
( cd "${X}/base" && git apply "${R0591_DECL}" ) || { echo "  [FAIL] R0591's declared hunk does not apply to ${BASE}"; exit 1; }
( cd "${ROOT}" && tar -c src/machine include ) | tar -x -C "${X}/new"
pp() { "${CC}" -std=c17 -E -P -I "$1/include" "$2" 2>/dev/null | grep -v '^[[:space:]]*$'; }
echo "=== R0541 7.2 (a): the OFF preprocessed identity against ${BASE} plus R0549's, R0551's, R0553's, R0556's, R0555's, R0557's, R0559's, R0562's, R0564's, R0563's, R0565's, R0580's, R0561's, R0583's, R0584's, R0585's, R0586's and R0591's declared hunks (${CC} $(${CC} -dumpfullversion 2>/dev/null)) ==="
for f in "${X}"/new/src/machine/*.c; do
    b="${f##*/}"; N=$((N + 1))
    if [ -f "${X}/base/src/machine/${b}" ]; then
        if [ "$(pp "${X}/base" "${X}/base/src/machine/${b}" | sha256sum)" = "$(pp "${X}/new" "${f}" | sha256sum)" ]; then :; else echo "  [FAIL] src/machine/${b}: the OFF preprocessing differs from ${BASE}'s"; FAIL=1; fi
    else
        if [ -n "$(pp "${X}/new" "${f}")" ]; then echo "  [FAIL] src/machine/${b} is new and preprocesses to something with AM_CORES undefined"; FAIL=1; fi
    fi
done
[ -n "$(ls "${X}"/base/src/machine/*.c 2>/dev/null)" ] || { echo "  [FAIL] no base units"; FAIL=1; }
for f in "${X}"/base/src/machine/*.c; do [ -f "${X}/new/src/machine/${f##*/}" ] || { echo "  [FAIL] src/machine/${f##*/} is gone"; FAIL=1; }; done
H=0
for h in "${X}"/new/include/aminds/*.h; do
    b="${h##*/}"; H=$((H + 1))
    printf '#include "aminds/%s"\n' "${b}" > "${X}/inc.c"
    if [ -f "${X}/base/include/aminds/${b}" ]; then
        if [ "$(pp "${X}/base" "${X}/inc.c" | sha256sum)" = "$(pp "${X}/new" "${X}/inc.c" | sha256sum)" ]; then :; else echo "  [FAIL] include/aminds/${b}: the OFF preprocessing differs from ${BASE}'s"; FAIL=1; fi
    else
        if [ -n "$(pp "${X}/new" "${X}/inc.c")" ]; then echo "  [FAIL] include/aminds/${b} is new and preprocesses to something with AM_CORES undefined"; FAIL=1; fi
    fi
done
[ "${FAIL}" -eq 0 ] && echo "  [PASS] CS7: the ${N} units of src/machine and the ${H} headers of include/aminds preprocess, with AM_CORES undefined, to ${BASE}'s text (new files to nothing)"
if [ "${OBJ}" -eq 1 ]; then
    OF=0
    for t in base new; do
        for f in "${X}/${t}"/src/machine/*.c; do
            "${CC}" -std=c17 -O2 -g0 -ffile-prefix-map="${X}/${t}"=. -I "${X}/${t}/include" -c "${f}" -o "${f%.c}.o" || { echo "  [FAIL] compile ${t} ${f##*/}"; OF=1; }
        done
    done
    for f in "${X}"/base/src/machine/*.o; do
        cmp -s "${f}" "${X}/new/src/machine/${f##*/}" || { echo "  [FAIL] 7.2 (b): src/machine/${f##*/} object differs"; OF=1; }
    done
    for f in "${X}"/new/src/machine/*.o; do
        [ -f "${X}/base/src/machine/${f##*/}" ] && continue
        if nm "${f}" | grep -q ' [TDBR] '; then echo "  [FAIL] 7.2 (b): the new unit ${f##*/} defines symbols with AM_CORES undefined"; OF=1; fi
    done
    [ "${OF}" -eq 0 ] && echo "  [PASS] 7.2 (b): the host objects of src/machine (-O2 -g0) equal ${BASE}'s, unit by unit; the new unit defines nothing"
    [ "${OF}" -eq 0 ] || FAIL=1
fi
exit "${FAIL}"
