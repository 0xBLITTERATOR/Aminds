#!/usr/bin/env bash
# mutate_presented_area.sh - R0550 Gate 3 (specs/presented_area.md 2, MA1-MA23). Model in force: Sonnet 5.5.
# Each mutant is one (or a few) text edits of a scratch copy of src/ and include/ (R0531's build_variant pattern); M0 (no edit) must pass every runner;
# every mutant must be KILLED by at least one of the runners its row names, each actually running its target (a runner that cannot build, hangs past
# 60 s or returns non-zero counts as a kill; an edit whose anchor is not found is an ERROR of this script, never a kill or a pass).
# Usage: bash mutate_presented_area.sh [MA-id ...]      (no argument: M0 and MA1-MA23)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
W="$(mktemp -d "${TMPDIR}/r0550_mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
ERR=0; SURV=0; KILLED=0; TOTAL=0
fresh() { rm -rf "${W}/t"; mkdir -p "${W}/t"; cp -r "${ROOT}/src" "${ROOT}/include" "${W}/t/"; }
# edit <file-under-t> <count> <old> <new>   (exact text; <count> occurrences must exist; python avoids sed escaping)
edit() {
    python3 - "$@" <<'PY' || { echo "  ERROR (script): edit anchor not found: $1 / $3"; ERR=$((ERR+1)); }
import sys
f, cnt, old, new = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
p = sys.argv[0]; import os
path = os.path.join(os.environ['W'], 't', f)
t = open(path, encoding='utf-8').read()
if t.count(old) != cnt: sys.exit('count %d != %d' % (t.count(old), cnt))
open(path, 'w', encoding='utf-8').write(t.replace(old, new))
PY
}
export W
run_runner() {   # $1 = name -> returns rc
    local S="${W}/t/src/hal/rpi4" I="${W}/t/include"
    case "$1" in
        PA)   R0550_SRC="${S}" R0550_INC="${I}" timeout 60 bash "${HERE}/run_presented_area_tests.sh" >/dev/null 2>&1 ;;
        INIT) R0550_SRC="${S}" R0550_INC="${I}" timeout 60 bash "${HERE}/run_init_tests.sh" >/dev/null 2>&1 ;;
        REP)  R0550_SRC="${S}" R0550_INC="${I}" R0550_MAIN="${S}/main.c" timeout 60 bash "${HERE}/run_replica_test.sh" >/dev/null 2>&1 ;;
        HASH) R0550_SRC="${S}" R0550_INC="${I}" timeout 60 bash "${HERE}/run_hash_test.sh" >/dev/null 2>&1 ;;
        PCHK) timeout 60 python3 -I -B "${HERE}/check_presented_area.py" "${W}/t" >/dev/null 2>&1 ;;
    esac
}
# verdict <id> <description> <runner...>
verdict() {
    local id="$1" d="$2"; shift 2; local r hit=""
    TOTAL=$((TOTAL+1))
    for r in "$@"; do
        if ! run_runner "${r}"; then hit="${r}"; break; fi
    done
    if [ "${id}" = M0 ]; then
        [ -z "${hit}" ] && echo "  as required  M0: the unmutated copy passes ${*}" || { echo "  *** M0 FAILS ${hit}: the harness itself is broken"; SURV=$((SURV+1)); }
    elif [ -n "${hit}" ]; then echo "  killed   ${id} ${d}  [by ${hit}]"; KILLED=$((KILLED+1))
    else echo "  *** SURVIVED  ${id} ${d}  [ran ${*}]"; SURV=$((SURV+1)); fi
}
want() { [ $# -eq 0 ] && return 0; local x; for x in "$@"; do [ "${x}" = "${ID}" ] && return 0; done; return 1; }
ARGS=("$@")
sel() { ID="$1"; [ ${#ARGS[@]} -eq 0 ] && return 0; local x; for x in "${ARGS[@]}"; do [ "${x}" = "$1" ] && return 0; done; return 1; }

H=src/hal/rpi4/am_fb_rpi4.h; C=src/hal/rpi4/am_fb_rpi4.c; M=src/hal/rpi4/main.c
echo "=== R0550: the presented area's mutants (specs/presented_area.md 2) ==="
sel M0 && { fresh; verdict M0 "" PA INIT REP HASH PCHK; }
sel MA1 && { fresh; edit $H 1 'return AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - am_fb_rpi4_margin(fb);' 'return AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD;'; edit $H 1 'return AM_CHIPSET_PAL_STD_WINDOW_PERIODS + 2u * am_fb_rpi4_margin(fb);' 'return AM_CHIPSET_PAL_STD_WINDOW_PERIODS;'; verdict MA1 "the margin ignored (258, 640) while the request is 672" PA; }
sel MA2 && { fresh; edit $H 1 'return AM_CHIPSET_PAL_STD_WINDOW_PERIODS + 2u * am_fb_rpi4_margin(fb);' 'return AM_CHIPSET_PAL_STD_WINDOW_PERIODS + am_fb_rpi4_margin(fb);'; verdict MA2 "margin on the left only (first 242, cols 656)" PA; }
sel MA3 && { fresh; edit $H 1 'return AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - am_fb_rpi4_margin(fb);' 'return AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - am_fb_rpi4_margin(fb) + 1u;'; verdict MA3 "first = 243" PA; }
sel MA4 && { fresh; edit $H 1 '(AM_FB_RPI4_PRES_BORDER_LORES * 2u)   /* a lores' '(AM_FB_RPI4_PRES_BORDER_LORES)   /* a lores'; verdict MA4 "the border in lores, not periods (margin 8)" PA; }
sel MA5 && { fresh; edit $C 2 'for (; x < cols && x < fb->width; x++) {' 'for (; x < n && x < fb->width; x++) {'; verdict MA5 "the black fill removed (columns 666..671 keep 0xAA)" PA; }
sel MA6 && { fresh; edit $C 2 '*(volatile uint32_t *)(row + (uintptr_t)x * 4u) = 0u;' '*(volatile uint32_t *)(row + (uintptr_t)x * 4u) = g_xrgb_lut[line->colour[first + (n ? n - 1u : 0u)] & 0x0FFFu];'; verdict MA6 "the fill replicates the last published colour (ratification D1 (b), the ratified ALTERNATIVE)" PA; }
sel MA7 && { fresh; edit $C 1 'n = line->units - first;' 'n = cols;'; verdict MA7 "n not capped by units (reads colour[908..911])" PA; }
sel MA8 && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/am_fb_rpi4.c'); t = open(p, encoding='utf-8').read()
a = 'line->colour[x + first]'; i = t.index(a)
open(p, 'w', encoding='utf-8').write(t[:i] + 'line->colour[x + AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD]' + t[i + len(a):])
PY
verdict MA8 "the woven body ignores the margin" PA; }
sel MA9 && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/main.c'); t = open(p, encoding='utf-8').read()
a = 'first = am_fb_rpi4_pres_first(fb);'; i = t.rindex(a)     # lut_on_line is the second replica
open(p, 'w', encoding='utf-8').write(t[:i] + 'first = am_fb_rpi4_pres_first(fb) + am_fb_rpi4_margin(fb);' + t[i + len(a):])
PY
verdict MA9 "lut_on_line keeps the standard crop (helper still named)" REP; }
sel MA10 && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/main.c'); t = open(p, encoding='utf-8').read()
a = 'for (; x < cols && x < fb->width; x++) {'; i = t.index(a)     # efficient_on_line is the first replica
open(p, 'w', encoding='utf-8').write(t[:i] + 'for (; x < AM_CHIPSET_PAL_STD_WINDOW_PERIODS && x < fb->width; x++) {' + t[i + len(a):])
PY
verdict MA10 "efficient_on_line fills x < STD_PERIODS" REP; }
sel MA11 && { fresh; edit $H 1 'return (cols < room) ? cols : room;' 'return cols;'; verdict MA11 "the copy range (242, 672)" PA; }
sel MA12 && { fresh; edit $C 1 'r = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT;
    } else if' 'w = 1u; r = 2u * AM_FB_RPI4_REQ_HEIGHT;
    } else if'; verdict MA12 "request_next: (wide, WIDE_ROWS) + REFUSED goes to (wide, 2*H)" PA; }
sel MA13 && { fresh; edit $C 1 ' && ev == AM_FB_EV_REFUSED) {' ') {'; verdict MA13 "request_next: UNDERGRANT at (std, NREQ*H) retries" PA; }
sel MA14 && { fresh; edit $C 1 'fb->margin_periods = am_fb_rpi4_margin_for_width(fb->width);' 'fb->margin_periods = g_req_wide ? AM_FB_RPI4_PRES_MARGIN_PERIODS : 0u;'; verdict MA14 "margin taken from the request, not the granted width" INIT PCHK; }
sel MA15 && { fresh; edit $C 1 '" lores pixels each side; machine data to period "' '" lores pixel each side; machine data to period "'; verdict MA15 "a boot line literal edited" PA INIT PCHK; }
# [Amended by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18: fb_on_line_panel repeats the window's vertical test after the base, so the bare test now
#  occurs twice in am_fb_rpi4.c; MA16's anchor carries fb_on_line's own next line (its "below the window" return) and still mutates the base's test, as before.
#  Was: 'if (win_row >= AM_CHIPSET_PAL_STD_WINDOW_LINES) {' alone.]
sel MA16 && { fresh; edit $C 1 'if (win_row >= AM_CHIPSET_PAL_STD_WINDOW_LINES) {
        return;   /* below the window */' 'if (win_row >= AM_CHIPSET_PAL_STD_WINDOW_LINES + 1u) {
        return;   /* below the window */'; verdict MA16 "a vertical change (LINES + 1)" PA; }
sel MA17 && { fresh; edit $C 1 ': am_fb_rpi4_req_width(g_req_wide);   /* R0550 (Gate 2 C3)' ': AM_FB_RPI4_REQ_WIDTH;   /* R0550 (Gate 2 C3)'; verdict MA17 "the zero width readback defaults to REQ_WIDTH (672) after a fallback request" INIT PCHK; }
sel MA18 && { fresh; edit $C 1 'if (fb->geom_fallback == 0u) {
                fb->geom_fallback = 1u;
            }' 'fb->geom_fallback = (g_req_wide ? 0u : 1u);'; verdict MA18 "geom_fallback assigned on every refused leg, overwriting the first cause" INIT PCHK; }
sel MA19 && { fresh; edit $C 1 'putu(fb->geom_wide_virt_h);' 'putu(fb->virt_height);'; verdict MA19 "the wide grant's digits not used: the line prints the second pass's" PA INIT; }
sel MA20 && { fresh; edit $C 1 'if (am_fb_rpi4_margin(fb) == AM_FB_RPI4_PRES_MARGIN_PERIODS) {' 'if (fb->geom_fallback == 0u) {'; verdict MA20 "the line selected from geom_fallback alone (a narrow grant prints the wide form)" INIT PA; }
sel MA21 && { fresh; edit $C 1 '    g_fc_virt_req = AM_FB_RPI4_WIDE_ROWS;
fc_request:' 'fc_request:'; edit $C 1 '    g_req_wide = 1u;          /*' '    /*'; verdict MA21 "g_req_wide / g_fc_virt_req not reset at the top of init" INIT PCHK; }
sel MA22 && { fresh; python3 - <<'PY'
import os, re
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/am_fb_rpi4.c'); t = open(p, encoding='utf-8').read()
m = re.search(r'    if \(fb->fc_nbuf < AM_FB_RPI4_FC_NMIN\n        && am_fb_rpi4_request_next\(g_req_wide.*?goto fc_request;\n    \}\n', t, re.S)
blk = m.group(0); t = t.replace(blk, '')
a = '    fb->fc_virt_h = granted_virt_h;\n    {'
assert t.count(a) == 1
t = t.replace(a, blk + a)          # the jump placed BEFORE fc_nbuf is set (and before geom_wide_virt_h is meaningful)
open(p, 'w', encoding='utf-8').write(t)
PY
verdict MA22 "the UNDERGRANT jump placed before fc_nbuf is set" PCHK INIT; }
sel MA23 && { fresh; edit $C 1 'r = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT;
    } else if' 'r = 2u * AM_FB_RPI4_REQ_HEIGHT;
    } else if'; verdict MA23 "the 1,024-row re-request issued from the wide state (ladder bypass)" PA INIT; }
sel MA23b && { fresh; edit $C 1 '        /* (std, NREQ * H) granted short: ADR-0084 D3.8 row 2' '        if (!wide && virt_rows == 2u * AM_FB_RPI4_REQ_HEIGHT && ev == AM_FB_EV_REFUSED) { if (wide_out) *wide_out = 0u; if (rows_out) *rows_out = 2u * AM_FB_RPI4_REQ_HEIGHT; return 1; }
        /* (std, NREQ * H) granted short: ADR-0084 D3.8 row 2'; verdict MA23b "a fourth request allowed (the 1,024-row request retried)" PA INIT; }
echo "mutants: ${KILLED} killed, ${SURV} survived (or M0 failed), ${ERR} script errors, of ${TOTAL} runs (M0 + MA1-MA23, MA23 in two forms)"
[ "${SURV}" -eq 0 ] && [ "${ERR}" -eq 0 ] && echo "R0550 mutants: ALL KILLED, M0 PASSES" && exit 0
echo "R0550 mutants: FAILED"; exit 1
