#!/usr/bin/env bash
# R0488 (ADR-0058 Amendment A2.D3 option (b)): the flip gating rule is spelled
# ONCE in the shipped governor and ONCE in the host test's truth table, and
# the two spellings are the same predicate - "flip iff (!lace || lof)".
# A change to one that does not change the other fails here.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MAIN="$ROOT/src/hal/rpi4/main.c"
TEST="$ROOT/releases/R0488_Interlace_Presentation/tests/host/test_interlace_presentation.c"
FB="$ROOT/src/hal/rpi4/am_fb_rpi4.c"
fail=0
pass() { echo "  [PASS] $1"; }
bad()  { echo "  [FAIL] $1"; fail=1; }
# [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D6.1 (the cut at the field
#  marker, Gate 3 part B): with AMINDS_FLIP_CUT the same gate is applied a second time, at the marker, by ks_cut (one cut per field pair under LACE,
#  "the gating rule of gov_present_gated, kept exactly"), and ks_cut hands the sink the field's parity there. So: OUTSIDE ks_cut main.c still
#  spells the gate exactly once (gov_present_gated) and set_field exactly once, as before; INSIDE ks_cut, which must lie under #ifdef
#  AM_CORES_FLIP_CUT, the gate is spelled exactly once with the same text and set_field is called exactly once, before it. A change to either
#  spelling that does not change the other fails here, as it always did. Without ks_cut in the file the checks below read exactly as before.]
KSCUT=$(awk '/^static void ks_cut\(void \*ctx\)$/,/^}/' "$MAIN")
OUTSIDE=$(awk '/^static void ks_cut\(void \*ctx\)$/{skip=1} !skip{print} skip&&/^}/{skip=0}' "$MAIN")
n=$(printf '%s\n' "$OUTSIDE" | grep -c 'if (!lace || lof) {')
[ "$n" = "1" ] && pass "main.c spells the gate 'if (!lace || lof)' exactly once outside ks_cut (gov_present_gated)" || bad "main.c spells the gate $n time(s) outside ks_cut, expected 1"
if [ -n "$KSCUT" ]; then
    k1=$(printf '%s\n' "$KSCUT" | grep -c 'if (!lace || lof) {'); k2=$(printf '%s\n' "$KSCUT" | grep -c 'am_fb_rpi4_set_field(fb, lace, lof);')
    kg=$(printf '%s\n' "$KSCUT" | grep -n 'if (!lace || lof) {' | cut -d: -f1); ks=$(printf '%s\n' "$KSCUT" | grep -n 'am_fb_rpi4_set_field(fb, lace, lof);' | cut -d: -f1)
    guard=$(awk '/^#ifdef AM_CORES_FLIP_CUT$/{d++} /^#endif/{if(d>0)d--} /^static void ks_cut\(void \*ctx\)$/{print (d>0)?"yes":"no"; exit}' "$MAIN")
    [ "$k1" = 1 ] && [ "$k2" = 1 ] && [ "$ks" -lt "$kg" ] && [ "$guard" = yes ] \
        && pass "R0546: ks_cut (under #ifdef AM_CORES_FLIP_CUT) spells the same gate once and hands the sink the field once, before the gate" \
        || bad "R0546: ks_cut spells the gate $k1 time(s) and set_field $k2 time(s) (want 1 and 1, set_field first; under #ifdef AM_CORES_FLIP_CUT: $guard)"
fi
n=$(grep -c 'int flips = (!lace || lof);' "$TEST")
[ "$n" = "1" ] && pass "the host test's truth table uses the same predicate" || bad "the host test's predicate differs ($n)"
n=$(printf '%s\n' "$OUTSIDE" | grep -c 'am_fb_rpi4_set_field(&g_fb, lace, lof);')   # [R0546: outside ks_cut, as above]
[ "$n" = "1" ] && pass "the governor hands the sink the field BEFORE the gate (set_field once, in gov_present_gated)" || bad "set_field call count in main.c: $n"
grep -q 'am_fb_rpi4_set_field(&g_fb, lace, lof);' "$MAIN" && awk '/static void gov_present_gated/,/^}/' "$MAIN" | grep -q 'am_fb_rpi4_flip(&g_fb, p);' && pass "the flip sits inside gov_present_gated" || bad "the flip is not inside gov_present_gated"
awk '/static void gov_present_and_track/,/^}/' "$MAIN" | grep -q 'am_audio_rpi4_elastic_field(&g_audio);' && pass "the elastic controller runs in gov_present_and_track, outside the gate" || bad "the controller is not where A3.1 anchors it"
n=$(grep -c 'woven = fb->lace & 1u;' "$FB")
[ "$n" = "1" ] && pass "fb_on_line tests the field state once per line" || bad "fb_on_line's per-line test count: $n"
# [Amended by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18 ("a: ratifico (Recommended)"), A1.1 and spec revision 3 6.2: the panel's line function,
#  fb_on_line_panel, runs after the base and overwrites the rows the base drew, so it READS the same field state the base read - fb->lace twice (the row rule and
#  the woven/doubled choice) and fb->field_parity once (the row rule), and writes neither. So the three-site counts below are taken OUTSIDE fb_on_line_panel's body,
#  exactly as before, and inside it the reads are counted exactly (2 and 1) with no store. Without fb_on_line_panel in the file the checks read exactly as before.]
PANEL=$(awk '/^static void fb_on_line_panel\(void \*ctx, const am_display_line_t \*line\)$/,/^}/' "$FB")
FBOUT=$(awk '/^static void fb_on_line_panel\(void \*ctx, const am_display_line_t \*line\)$/{skip=1} !skip{print} skip&&/^}/{skip=0}' "$FB")
n=$(printf '%s\n' "$FBOUT" | grep -c 'fb->lace')
# the sink reads fb->lace exactly at the per-line test, the set_field store, and init
[ "$n" = "3" ] && pass "fb->lace is read/written at exactly three sites (init, set_field, the per-line test)" || bad "fb->lace appears $n time(s) in am_fb_rpi4.c, expected 3"
n=$(printf '%s\n' "$FBOUT" | grep -c 'fb->field_parity')
# [AMENDED BY NAME, R0579 Gate 3, 2026-12-04 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt
#  section 4 row "check_interlace_gating.sh ... an amended anchor is a declared finding"; gate3_implementation_notes.txt F-10): A5.D2's tail writes line w-1's
#  columns head..head+tail-1 from row w's arrival, into line w-1's row by THE SAME row rule (VA-2.3, VA-2.6: ttop = (win_row - 1) * 2 + (woven ? parity : 0)), so
#  the row rule is spelled twice in fb_on_line (the head's row and the tail's row) and fb->field_parity is read at four sites: init, set_field, the head's row
#  rule, the tail's row rule. The per-line LACE test (woven = fb->lace & 1u, below) is still ONE per line and fb->lace still three sites. This line read 3.]
# [AMENDED BY NAME, R0581 Gate 3, 2026-12-06 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
#  R0581 specs/full_height.txt section 4 row "check_interlace_gating.sh ... an amended anchor is a declared finding"; gate3_implementation_notes.txt F-14): FH-2.3b's
#  black at vpos 311 writes line 311's tail and line 312's head black into THEIR rows by THE SAME row rule (btop = (win_row + 1) * 2 + (woven ? parity : 0), ttop =
#  win_row * 2 + (woven ? parity : 0)), so fb->field_parity is read at six sites: init, set_field, the head's and the tail's row rule, and the black's two rows. The
#  per-line LACE test (woven = fb->lace & 1u) is still ONE per line and fb->lace still three sites; nothing stores the parity outside set_field and init. This line read 4.]
[ "$n" = "6" ] && pass "fb->field_parity likewise (init, set_field, the row rule for the head and for the tail, R0579, and for the two black rows at vpos 311, R0581)" || bad "fb->field_parity appears $n time(s), expected 6"
if [ -n "$PANEL" ]; then
    p1=$(printf '%s\n' "$PANEL" | grep -c 'fb->lace & 1u'); p2=$(printf '%s\n' "$PANEL" | grep -c 'fb->lace'); p3=$(printf '%s\n' "$PANEL" | grep -c 'fb->field_parity & 1u'); p4=$(printf '%s\n' "$PANEL" | grep -c 'fb->field_parity')
    p5=$(printf '%s\n' "$PANEL" | grep -cE 'fb->(lace|field_parity)[[:space:]]*=[^=]')
    [ "$p1" = 2 ] && [ "$p2" = 2 ] && [ "$p3" = 1 ] && [ "$p4" = 1 ] && [ "$p5" = 0 ] \
        && pass "R0564: fb_on_line_panel reads fb->lace twice and fb->field_parity once, the base's own forms, and stores neither" \
        || bad "R0564: fb_on_line_panel's field-state reads: lace $p1/$p2 (want 2/2), field_parity $p3/$p4 (want 1/1), stores $p5 (want 0)"
fi
[ $fail = 0 ] && echo "check_interlace_gating: PASS" || { echo "check_interlace_gating: FAIL"; exit 1; }
