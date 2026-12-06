#!/usr/bin/env bash
# mutate_visible_area.sh - R0579 Gate 3 (specs/visible_area.txt 3.1, MV1-MV36). Model in force: Opus 5.5.
# R0550's mutate_presented_area.sh shape: each mutant is one (or a few) exact text edits of a scratch copy of src/ and include/; M0 (no edit) must pass
# every runner; every mutant must be KILLED by at least one of the runners its row names, each actually running its target (a runner that cannot build,
# hangs past 120 s or returns non-zero counts as a kill; an edit whose anchor is not found the stated number of times is an ERROR of this script, never a
# kill or a pass). DECLARED EQUIVALENT (run, expected to survive the behavioural runners, and reported as such): MV31 (pres_cols as 640 + 2 x margin:
# W-a is centred, so 640 + 2 x 72 = 784, MID and STD likewise; the table form is pinned structurally by check_visible_area.py P1) and MV9 (the
# `win_row != 0` test removed: the target-row guard of VA-2.3 refuses "row -2", because (0 - 1) * 2 wraps to 0xFFFFFFFE >= height; MV9b removes both
# and must die). Usage: bash mutate_visible_area.sh <libaminds_machine.a> [MV-id ...]      (no id: M0 and every MV)
set -u
LIB="${1:?usage: mutate_visible_area.sh <libaminds_machine.a> [MV-id ...]}"; shift
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
W="$(mktemp -d "${TMPDIR}/r0579_mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
export W
ERR=0; SURV=0; KILLED=0; TOTAL=0; EQUIV=0
fresh() { rm -rf "${W}/t"; mkdir -p "${W}/t"; cp -r "${ROOT}/src" "${ROOT}/include" "${W}/t/"; }
# edit <file-under-t> <count> <old> <new>   (exact text; <count> occurrences must exist)
edit() {
    python3 - "$@" <<'PY' || { echo "  ERROR (script): edit anchor not found: $1 / $(printf '%s' "$3" | head -c 80)"; ERR=$((ERR+1)); }
import sys, os
f, cnt, old, new = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
path = os.path.join(os.environ['W'], 't', f)
t = open(path, encoding='utf-8').read()
if t.count(old) != cnt: sys.exit('count %d != %d' % (t.count(old), cnt))
open(path, 'w', encoding='utf-8').write(t.replace(old, new))
PY
}
run_runner() {   # $1 = name -> rc
    local S="${W}/t/src/hal/rpi4" I="${W}/t/include"
    case "$1" in
        VA)    R0579_SRC="${S}" R0579_INC="${I}" timeout 120 bash "${HERE}/run_visible_area_tests.sh" >/dev/null 2>&1 ;;
        INIT)  R0579_SRC="${S}" R0579_INC="${I}" timeout 120 bash "${HERE}/run_init_va.sh" >/dev/null 2>&1 ;;
        PANEL) R0579_SRC="${S}" R0579_INC="${I}" timeout 120 bash "${HERE}/run_va_panel.sh" >/dev/null 2>&1 ;;
        REP)   R0579_SRC="${S}" R0579_INC="${I}" R0579_MAIN="${S}/main.c" timeout 120 bash "${HERE}/run_replica_va.sh" >/dev/null 2>&1 ;;
        HASH)  R0579_SRC="${S}" R0579_INC="${I}" timeout 120 bash "${HERE}/run_hash_va.sh" >/dev/null 2>&1 ;;
        DET)   R0579_SRC="${S}" R0579_INC="${I}" timeout 120 bash "${HERE}/run_det.sh" "${LIB}" >/dev/null 2>&1 ;;
        PCHK)  timeout 120 python3 -I -B "${HERE}/check_visible_area.py" "${W}/t" >/dev/null 2>&1 ;;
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
# equivalent <id> <description> <behavioural runners...> -- <structural runner or nothing>: survives the behavioural runners (declared), dies by the pin if one is named
equivalent() {
    local id="$1" d="$2"; shift 2; local r hit="" pin=""
    TOTAL=$((TOTAL+1))
    while [ $# -gt 0 ] && [ "$1" != "--" ]; do if ! run_runner "$1"; then hit="$1"; fi; shift; done
    [ $# -gt 0 ] && shift
    [ $# -gt 0 ] && { pin="$1"; run_runner "${pin}" && pin="${pin}:SURVIVED" || pin="${pin}:killed"; }
    if [ -z "${hit}" ]; then echo "  EQUIVALENT (declared) ${id} ${d}  [behaviour unchanged${pin:+; structural pin ${pin}}]"; EQUIV=$((EQUIV+1))
        case "${pin}" in *SURVIVED) echo "  *** the structural pin of ${id} did not fire"; SURV=$((SURV+1)) ;; esac
    else echo "  *** ${id} declared equivalent but ${hit} killed it: the declaration is wrong"; SURV=$((SURV+1)); fi
}
ARGS=("$@")
sel() { [ ${#ARGS[@]} -eq 0 ] && return 0; local x; for x in "${ARGS[@]}"; do [ "${x}" = "$1" ] && return 0; done; return 1; }

H=src/hal/rpi4/am_fb_rpi4.h; C=src/hal/rpi4/am_fb_rpi4.c; M=src/hal/rpi4/main.c
TAILIF='    if (tail != 0u && win_row != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);'
# R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; R0581
#  specs/full_height.txt section 4 "moved anchors re-pointed"; R0581 gate3_implementation_notes.txt F-17). R0581 moved the text these mutants anchor on, and each
#  is re-pointed at the moved text with THE SAME mutation, marked "R0581:" on its line: MV8 and MV32 (the window guards read nl = am_fb_rpi4_lines(fb) and the
#  tall frame), MV9b, MV10 and MV30 (FH-2.3b's black at vpos 311 repeats the tail's target guard and trow line, so the anchor carries the tail block's own
#  preceding line), MV15 and MV16 (am_fb_rpi4_copy_lines gains the tall case in front; the mutation removes R0579's + 1 behind it), MV25 (g_req_rung =
#  FB_FIRST_RUNG) and MV29 (the guard's comment). TAILGUARD below is the tail block's guard with its ttop line.
TAILGUARD='(win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);

        if (ttop + (woven ? 0u : 1u) < fb->height) {'
TAILGUARD1='(win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);

        if (1) {'
echo "=== R0579: the visible area's mutants (specs/visible_area.txt 3.1) ==="
sel M0 && { fresh; verdict M0 "" VA INIT PANEL REP HASH DET PCHK; }
sel MV1 && { fresh; edit $C 1 "${TAILIF}" '    if (0 && tail != 0u && win_row != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);'; verdict MV1 "the tail never written (A3's rule: nothing from the next row)" VA; }
sel MV2 && { fresh; edit $C 1 "${TAILIF}" '    if (tail != 0u && win_row < AM_CHIPSET_PAL_STD_WINDOW_LINES) {
        uint32_t ttop = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);'; verdict MV2 "the tail read from the SAME row w (line w's tail from row w's periods 0..29)" VA; }
sel MV3 && { fresh; edit $C 2 'g_xrgb_lut[line->colour[x] & 0x0FFFu]' 'g_xrgb_lut[line->colour[x + 1u] & 0x0FFFu]'; verdict MV3 "the tail read at the wrong offset (colour[x + 1])" VA; }
sel MV3b && { fresh; edit $C 2 'g_xrgb_lut[line->colour[x] & 0x0FFFu]' 'g_xrgb_lut[line->colour[x + first] & 0x0FFFu]'; verdict MV3b "the tail read from period F_W (colour[x + first])" VA; }
sel MV4 && { fresh; edit $C 1 '        uint32_t ttop = (win_row - 1u) * 2u + (woven' '        uint32_t ttop = win_row * 2u + (woven'; verdict MV4 "the tail written into line w instead of line w-1" VA; }
sel MV5 && { fresh; edit $C 1 '                    *(volatile uint32_t *)(trow2 + (uintptr_t)x * 4u) = v;   /* D3: x2 (LACE clear) */' ''; verdict MV5 "the tail written into line w-1's FIRST row only with LACE clear" VA; }
sel MV6 && { fresh; edit $C 1 "${TAILIF}" '    if (tail != 0u && win_row != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u;'; verdict MV6 "the tail written without the woven parity" VA; }
sel MV7 && { fresh; edit $C 2 'for (; x < head && x < fb->width; x++) {' 'for (; x < head + tail && x < fb->width; x++) {'; verdict MV7 "an eager black (revision 1's rule): row v's arrival blacks its own tail columns" VA; }
sel MV8 && { fresh; edit $C 1 '    if (win_row > nl || (win_row == nl && (tail == 0u || tall))) {
        return;   /* below the frame' '    if (win_row >= nl) {
        return;   /* below the frame'; verdict MV8 "the arrival w = 300 dropped by the old win_row guard" VA; }
sel MV9 && { fresh; edit $C 1 "${TAILIF}" '    if (tail != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);'; equivalent MV9 "the win_row != 0 test removed (the target guard refuses row -2: unsigned wrap)" VA --; }
sel MV9b && { fresh; edit $C 1 "${TAILIF}" '    if (tail != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);'; edit $C 1 "${TAILGUARD}" "${TAILGUARD1}"; verdict MV9b "w = 44 writes a tail at row -2 (both the win_row test and the target guard removed)" VA; }
sel MV10 && { fresh; edit $C 1 "${TAILGUARD}" "${TAILGUARD1}"; verdict MV10 "the tail's target guard missing" VA; }
sel MV11 && { fresh; edit $C 1 '    if (n > head) {
        n = head;
    }
    if (n > fb->width) {
        n = fb->width;
    }
    row = (volatile uint8_t *)fb->base + back_off' '    if (n > am_fb_rpi4_pres_cols(fb)) {
        n = am_fb_rpi4_pres_cols(fb);
    }
    if (n > fb->width) {
        n = fb->width;
    }
    row = (volatile uint8_t *)fb->base + back_off'; verdict MV11 "the head loop runs to cols (reads the sentinel)" VA; }
sel MV12 && { fresh; edit $C 1 '    if (line->units > first) {
        n = line->units - first;
    }
    if (n > head) {
        n = head;
    }
    if (n > fb->width) {
        n = fb->width;
    }
    row = (volatile uint8_t *)fb->base + back_off' '    n = head;
    if (n > fb->width) {
        n = fb->width;
    }
    row = (volatile uint8_t *)fb->base + back_off'; verdict MV12 "n not capped by U" VA; }
sel MV13 && { fresh; edit $C 1 '            if (head + nt > fb->width) {
                nt = (fb->width > head) ? fb->width - head : 0u;
            }
            nu = (line->units < nt) ? line->units : nt;
            if (woven) {' '            nu = (line->units < nt) ? line->units : nt;
            if (woven) {'; verdict MV13 "the tail not bounded by fb->width" VA INIT; }
sel MV14 && { fresh; edit $C 1 '    if (fb->fc_on) {
        fb->fc_rows_after_marker[fb->fc.d]++;
    }' '    if (fb->fc_on && win_row < AM_CHIPSET_PAL_STD_WINDOW_LINES) {
        fb->fc_rows_after_marker[fb->fc.d]++;
    }'; verdict MV14 "fc_rows_after_marker not incremented at w = 300" VA; }
sel MV14b && { fresh; edit $C 1 '    if (fb->fc_on) {
        fb->fc_rows_after_marker[fb->fc.d]++;
    }' '    if (fb->fc_on) {
        fb->fc_rows_after_marker[fb->fc.d] += (win_row == AM_CHIPSET_PAL_STD_WINDOW_LINES) ? 2u : 1u;
    }'; verdict MV14b "fc_rows_after_marker incremented twice at w = 300" VA; }
sel MV15 && { fresh; edit $H 1 '    return am_fb_rpi4_tail_cols(fb) ? 0u : am_fb_rpi4_pres_first(fb);' '    return am_fb_rpi4_pres_first(fb) + (am_fb_rpi4_tail_cols(fb) ? 56u : 0u);'; edit $H 1 '    return am_fb_rpi4_tail_cols(fb) ? AM_FB_RPI4_LINE_PERIODS : am_fb_rpi4_pres_cols(fb);' '    return am_fb_rpi4_tail_cols(fb) ? 670u : am_fb_rpi4_pres_cols(fb);'; edit $H 1 'AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES + (am_fb_rpi4_tail_cols(fb) ? 1u : 0u);' 'AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES;'; verdict MV15 "the copy range left at (242, 670, 256 lines)" VA DET; }
sel MV16 && { fresh; edit $H 1 'AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES + (am_fb_rpi4_tail_cols(fb) ? 1u : 0u);' 'AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES;'; verdict MV16 "the copy range (0, 908) with 256 lines" VA DET; }
sel MV17 && { fresh; edit $H 1 '    return am_fb_rpi4_tail_cols(fb) ? AM_FB_RPI4_LINE_PERIODS : am_fb_rpi4_pres_cols(fb);' '    return am_fb_rpi4_tail_cols(fb) ? AM_FB_RPI4_LINE_PERIODS + 5u : am_fb_rpi4_pres_cols(fb);'; verdict MV17 "the copy range (0, 913)" VA DET; }
sel MV18 && { fresh; edit $C 1 ': (granted_w >= AM_FB_RPI4_MID_PERIODS) ? AM_FB_RPI4_MID_MARGIN_PERIODS : 0u;' ': (granted_w >= AM_FB_RPI4_MID_PERIODS) ? AM_FB_RPI4_PRES_MARGIN_PERIODS : 0u;'; verdict MV18 "margin_for_width returns the WIDE margin for 672 <= w < 784" VA INIT; }
sel MV19 && { fresh; edit $C 1 'fb->margin_periods = am_fb_rpi4_margin_for_width(fb->width);' 'fb->margin_periods = am_fb_rpi4_margin_for_width(am_fb_rpi4_req_width(g_req_rung));'; verdict MV19 "the margin taken from the request at the call site" INIT; }
sel MV20 && { fresh; edit $C 1 '        g = 1u;
        r = AM_FB_RPI4_WIDE_ROWS;' '        g = (ev == AM_FB_EV_REFUSED) ? 0u : 1u;
        r = AM_FB_RPI4_WIDE_ROWS;'; verdict MV20 "request_next: (2) + REFUSED goes to (0, ...)" VA INIT; }
sel MV21 && { fresh; edit $C 1 '        /* A3.D5'"'"'s rows, one rung down: the standard window with 3,072 rows, before the 1,024-row re-request, so the flip core is kept */
        g = 0u;' '        /* A3.D5'"'"'s rows, one rung down: the standard window with 3,072 rows, before the 1,024-row re-request, so the flip core is kept */
        g = (ev == AM_FB_EV_UNDERGRANT) ? 1u : 0u;'; verdict MV21 "request_next: (1) + UNDERGRANT retries rung 1" VA INIT; }
sel MV22 && { fresh; edit $C 1 '                } else if (from == 1u) {
                    if (fb->geom_second == 0u) {
                        fb->geom_second = 1u;' '                } else if (from == 1u) {
                    fb->geom_fallback = 1u;
                    if (fb->geom_second == 0u) {
                        fb->geom_second = 1u;'; edit $C 1 '                fb->geom_mid_nbuf = fc_n;' '                fb->geom_mid_nbuf = fc_n;
                fb->geom_fallback = 2u;'; verdict MV22 "geom_fallback overwritten by the second cause" INIT; }
sel MV23 && { fresh; edit $C 1 '                fb->geom_wide_virt_h = fb->fc_virt_h;
                fb->geom_wide_nbuf = fc_n;' ''; verdict MV23 "geom_wide_* not saved before the jump" INIT; }
sel MV24 && { fresh; edit $C 1 ': am_fb_rpi4_req_width(g_req_rung);   /* R0550 (Gate 2 C3)' ': AM_FB_RPI4_REQ_WIDTH;   /* R0550 (Gate 2 C3)'; verdict MV24 "the zero-width readback defaults to REQ_WIDTH" INIT; }
sel MV25 && { fresh; edit $C 1 '    g_req_rung = FB_FIRST_RUNG;   /*' '    /*'; verdict MV25 "g_req_rung not reset at the top of init" INIT; }
sel MV26 && { fresh; edit $C 1 '    if (m == AM_FB_RPI4_PRES_MARGIN_PERIODS) {
        /* the WIDE form' '    if (fb->geom_fallback == 0u) {
        /* the WIDE form'; verdict MV26 "the line selected from geom_fallback alone" VA INIT; }
sel MV26b && { fresh; edit $C 1 'the standard window centred; machine data to period ' 'the standard window centred; machine data up to period '; verdict MV26b "a boot-line literal edited" VA INIT; }
sel MV27 && { fresh; edit $M 1 '            uint32_t v = g_rpo_lut[line->colour[x] & 0x0FFFu];' '            uint32_t v = 0u;'; verdict MV27 "lut_on_line keeps A3's tail (black from no data)" REP; }
sel MV27b && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/main.c'); t = open(p, encoding='utf-8').read()
i = t.index('static void efficient_on_line('); j = t.index('\n}\n', i)
body = t[i:j]
old = '    if (n > head) {\n        n = head;\n    }'
assert body.count(old) == 1
body = body.replace(old, '    if (n > am_fb_rpi4_pres_cols(fb)) {\n        n = am_fb_rpi4_pres_cols(fb);\n    }')
open(p, 'w', encoding='utf-8').write(t[:i] + body + t[j:])
PY
verdict MV27b "efficient_on_line keeps the old crop (n capped by cols)" REP; }
sel MV28 && { fresh; edit $C 1 '    px0 = (cols - AM_FB_PANEL_W) / 2u;
    src = p->buf' '    px0 = (am_fb_rpi4_head_cols(fb) - AM_FB_PANEL_W) / 2u;
    src = p->buf'; verdict MV28 "the panel's px0 computed from the head" PANEL; }
sel MV28b && { fresh; edit $C 1 '    px0 = (cols - AM_FB_PANEL_W) / 2u;
    src = p->buf' '    px0 = (AM_FB_RPI4_REQ_WIDTH_STD - AM_FB_PANEL_W) / 2u;
    src = p->buf'; verdict MV28b "the panel's px0 computed from REQ_WIDTH_STD" PANEL; }
sel MV29 && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/am_fb_rpi4.c'); t = open(p, encoding='utf-8').read()
tap = '#ifdef AM_CORES_FRAME_HASH\n    /* R0542 (ADR-0081 D8.4, RATIFIED by Francesco 2026-10-12): the frame hash of the H and W images, the FIRST statement'
i = t.index(tap); j = t.index('#endif\n', i) + len('#endif\n')
blk = t[i:j]; t = t[:i] + t[j:]
a = '        return;   /* below the frame\'s lines: on a 512 rung with a tail only the row after the last line still writes, its tail; on the tall frame nothing */\n    }\n'   # R0581: the guard's comment
assert t.count(a) == 1
t = t.replace(a, a + blk)
open(p, 'w', encoding='utf-8').write(t)
PY
verdict MV29 "the hash tap moved after the window guard (after the tail/head dispatch begins)" HASH PCHK; }
sel MV29b && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/am_fb_rpi4.c'); t = open(p, encoding='utf-8').read()
tap = '#ifdef AM_CORES_FRAME_HASH\n    /* R0542 (ADR-0081 D8.4, RATIFIED by Francesco 2026-10-12): the frame hash of the H and W images, the FIRST statement'
i = t.index(tap); j = t.index('#endif\n', i) + len('#endif\n')
blk = t[i:j]; t = t[:i] + t[j:]
a = '    if (fb == NULL || !fb->ready || line == NULL) {\n        return;\n    }\n    /*\n     * R0488 (ADR-0058 Amendment A2, RATIFIED 2026-09-23): ONE test per'
assert t.count(a) == 1
k = t.index(a) + len('    if (fb == NULL || !fb->ready || line == NULL) {\n        return;\n    }\n')
t = t[:k] + blk + t[k:]
open(p, 'w', encoding='utf-8').write(t)
PY
verdict MV29b "the hash tap moved after the ready test" HASH PCHK; }
sel MV30 && { fresh; edit $C 1 '            uint32_t nu;
            volatile uint8_t *trow = (volatile uint8_t *)fb->base + back_off + (uintptr_t)ttop * fb->pitch' '            uint32_t nu;
            volatile uint8_t *trow = (volatile uint8_t *)fb->base + (uintptr_t)(fb->back_parity & 1u) * (uintptr_t)fb->height * (uintptr_t)fb->pitch + (uintptr_t)ttop * fb->pitch'; verdict MV30 "the tail written into the buffer back_parity names while D is the draw buffer" VA; }
sel MV31 && { fresh; edit $H 1 '    return (m == AM_FB_RPI4_PRES_MARGIN_PERIODS) ? AM_FB_RPI4_PRES_PERIODS
         : (m == AM_FB_RPI4_MID_MARGIN_PERIODS) ? AM_FB_RPI4_MID_PERIODS : AM_CHIPSET_PAL_STD_WINDOW_PERIODS;' '    return AM_CHIPSET_PAL_STD_WINDOW_PERIODS + 2u * m;'; equivalent MV31 "pres_cols computed as 640 + 2 x margin (the symmetric shape)" VA INIT PANEL REP DET -- PCHK; }
sel MV32 && { fresh; edit $C 1 '    if (win_row >= nl) {
        return;   /* the row after the last line (row 300 on a 512 rung): the tail only */' '    if (win_row > nl) {
        return;   /* the row after the last line (row 300 on a 512 rung): the tail only */'; verdict MV32 "a vertical change (LINES + 1: row 300 draws a head)" VA; }
sel MV32b && { fresh; edit $C 1 '        uint32_t ttop = (win_row - 1u) * 2u + (woven' '        uint32_t ttop = (win_row + 1u) * 2u + (woven'; verdict MV32b "a vertical change (the tail target at line w+1)" VA; }
sel MV33 && { fresh; edit $C 1 "${TAILIF}" '    static uint32_t r0579_prev = 0xFFFFu;
    uint32_t r0579_skip = (line->vpos != r0579_prev + 1u);
    r0579_prev = line->vpos;
    if (tail != 0u && win_row != 0u && !r0579_skip) {
        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);'; verdict MV33 "the sink keeps a previous-vpos word and skips a tail when vpos did not increment by one" VA; }
sel MV34 && { fresh; edit $C 1 '            uint32_t nt = tail;' '            uint32_t nt = am_fb_rpi4_pres_cols(fb) - head;'; verdict MV34 "the pad written (the tail runs to cols - head, reading colour[30..])" VA; }
sel MV35 && { fresh; edit $C 1 '    puts("granted width=");
    putu(fb->width);' '    puts("granted width=");
    putu(AM_FB_RPI4_REQ_WIDTH);'; verdict MV35 "the boot line prints the granted width from a constant" VA INIT; }
sel MV35b && { fresh; edit $C 1 '    puts(", pitch=");
    putu(fb->pitch);' '    puts(", pitch=");
    putu(4u * AM_FB_RPI4_REQ_WIDTH);'; verdict MV35b "the boot line prints the pitch from a constant" VA INIT; }
sel MV36 && { fresh; edit $H 1 '    return (end < AM_FB_RPI4_BLANK_START_PERIOD) ? end : AM_FB_RPI4_BLANK_START_PERIOD;' '    return end;'; verdict MV36 "write_end not clipped at BLANK_START (min removed)" VA; }
echo "mutants: ${KILLED} killed, ${EQUIV} declared equivalent, ${SURV} survived (or M0 failed, or a declaration wrong), ${ERR} script errors, of ${TOTAL} runs"
[ "${SURV}" -eq 0 ] && [ "${ERR}" -eq 0 ] && echo "R0579 mutants: ALL KILLED (equivalents as declared), M0 PASSES" && exit 0
echo "R0579 mutants: FAILED"; exit 1
