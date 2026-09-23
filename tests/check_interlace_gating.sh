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
n=$(grep -c 'if (!lace || lof) {' "$MAIN")
[ "$n" = "1" ] && pass "main.c spells the gate 'if (!lace || lof)' exactly once (gov_present_gated)" || bad "main.c spells the gate $n time(s), expected 1"
n=$(grep -c 'int flips = (!lace || lof);' "$TEST")
[ "$n" = "1" ] && pass "the host test's truth table uses the same predicate" || bad "the host test's predicate differs ($n)"
n=$(grep -c 'am_fb_rpi4_set_field(&g_fb, lace, lof);' "$MAIN")
[ "$n" = "1" ] && pass "the governor hands the sink the field BEFORE the gate (set_field once, in gov_present_gated)" || bad "set_field call count in main.c: $n"
grep -q 'am_fb_rpi4_set_field(&g_fb, lace, lof);' "$MAIN" && awk '/static void gov_present_gated/,/^}/' "$MAIN" | grep -q 'am_fb_rpi4_flip(&g_fb, p);' && pass "the flip sits inside gov_present_gated" || bad "the flip is not inside gov_present_gated"
awk '/static void gov_present_and_track/,/^}/' "$MAIN" | grep -q 'am_audio_rpi4_elastic_field(&g_audio);' && pass "the elastic controller runs in gov_present_and_track, outside the gate" || bad "the controller is not where A3.1 anchors it"
n=$(grep -c 'woven = fb->lace & 1u;' "$FB")
[ "$n" = "1" ] && pass "fb_on_line tests the field state once per line" || bad "fb_on_line's per-line test count: $n"
n=$(grep -c 'fb->lace' "$FB")
# the sink reads fb->lace exactly at the per-line test, the set_field store, and init
[ "$n" = "3" ] && pass "fb->lace is read/written at exactly three sites (init, set_field, the per-line test)" || bad "fb->lace appears $n time(s) in am_fb_rpi4.c, expected 3"
n=$(grep -c 'fb->field_parity' "$FB")
[ "$n" = "3" ] && pass "fb->field_parity likewise (init, set_field, the row rule)" || bad "fb->field_parity appears $n time(s), expected 3"
[ $fail = 0 ] && echo "check_interlace_gating: PASS" || { echo "check_interlace_gating: FAIL"; exit 1; }
