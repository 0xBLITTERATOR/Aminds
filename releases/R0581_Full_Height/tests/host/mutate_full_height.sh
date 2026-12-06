#!/usr/bin/env bash
# mutate_full_height.sh - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
# specs/full_height.txt revision 3, section 3.1, MT1-MT41). Model in force: Opus 5.5.
# R0579's mutate_visible_area.sh shape: each mutant is one (or a few) exact text edits of a scratch copy of src/ and include/; M0 (no edit) must pass every
# runner; every mutant must be KILLED by at least one of the runners its row names, each actually running its target (a runner that cannot build, hangs
# past 300 s or returns non-zero counts as a kill; an edit whose anchor is not found the stated number of times is an ERROR of this script, never a kill
# or a pass). DECLARED EQUIVALENT (run, expected to survive the behavioural runners, reported as such, and killed by the structural pin named):
#   MT39a  the black on the 512 frames: on a 512 frame vpos 311 is window row 267 >= 256 lines, so every sink returns at `win_row >= nl` before the
#          black block; dropping the `tall &&` from its condition changes no store (behaviour pinned by T-SHORT (f) and T-S512); check_full_height.py Q8
#          pins the condition's text.
# Usage: bash mutate_full_height.sh <libaminds_machine.a> [MT-id ...]      (no id: M0 and every MT)
set -u
LIB="${1:?usage: mutate_full_height.sh <libaminds_machine.a> [MT-id ...]}"; shift
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
W="$(mktemp -d "${TMPDIR}/r0581_mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
export W
ERR=0; SURV=0; KILLED=0; TOTAL=0; EQUIV=0
fresh() { rm -rf "${W}/t"; mkdir -p "${W}/t"; cp -r "${ROOT}/src" "${ROOT}/include" "${W}/t/"; ln -s "${ROOT}/releases" "${W}/t/releases"; }
# edit <file-under-t> <count> <old> <new>   (exact text; <count> occurrences must exist; all replaced)
# editn <file-under-t> <count> <nth> <old> <new>   (<count> occurrences must exist; only the nth (1-based) replaced)
edit() { editn "$1" "$2" 0 "$3" "$4"; }
editn() {
    python3 - "$@" <<'PY' || { echo "  ERROR (script): edit anchor not found: $1 / $(printf '%s' "$4" | head -c 80)"; ERR=$((ERR+1)); }
import sys, os
f, cnt, nth, old, new = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5]
path = os.path.join(os.environ['W'], 't', f)
t = open(path, encoding='utf-8').read()
if t.count(old) != cnt: sys.exit('count %d != %d' % (t.count(old), cnt))
if nth == 0:
    t = t.replace(old, new)
else:
    i = -1
    for _ in range(nth): i = t.index(old, i + 1)
    t = t[:i] + new + t[i + len(old):]
open(path, 'w', encoding='utf-8').write(t)
PY
}
run_runner() {   # $1 = name -> rc
    local S="${W}/t/src/hal/rpi4" I="${W}/t/include"
    case "$1" in
        FH)    R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_full_height_tests.sh" >/dev/null 2>&1 ;;
        INIT)  R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_init_fh.sh" >/dev/null 2>&1 ;;
        PANEL) R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_fh_panel.sh" >/dev/null 2>&1 ;;
        CLEAN) R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_clean_fh.sh" >/dev/null 2>&1 ;;
        REP)   R0581_SRC="${S}" R0581_INC="${I}" R0581_MAIN="${S}/main.c" timeout 300 bash "${HERE}/run_replica_fh.sh" >/dev/null 2>&1 ;;
        HASH)  R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_hash_fh.sh" >/dev/null 2>&1 ;;
        DET)   R0581_SRC="${S}" R0581_INC="${I}" timeout 600 bash "${HERE}/run_det_fh.sh" "${LIB}" >/dev/null 2>&1 ;;
        PCHK)  timeout 300 python3 -I -B "${HERE}/check_full_height.py" "${W}/t" >/dev/null 2>&1 ;;
        CFG)   timeout 120 bash "${HERE}/check_config_r0581.sh" "${S}/config.txt" >/dev/null 2>&1 ;;
        SPELL) DWS_ROOT="${W}/t" timeout 300 bash "${ROOT}/tests/check_display_window_spelling.sh" >/dev/null 2>&1 ;;
    esac
}
verdict() {   # verdict <id> <description> <runner...>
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
equivalent() {   # equivalent <id> <description> <behavioural runners...> -- <structural pin>
    local id="$1" d="$2"; shift 2; local hit="" pin=""
    TOTAL=$((TOTAL+1))
    while [ $# -gt 0 ] && [ "$1" != "--" ]; do if ! run_runner "$1"; then hit="$1"; fi; shift; done
    [ $# -gt 0 ] && shift
    [ $# -gt 0 ] && { pin="$1"; run_runner "${pin}" && pin="${pin}:SURVIVED" || pin="${pin}:killed"; }
    if [ -z "${hit}" ] && [ "${pin#*:}" = killed ]; then echo "  EQUIVALENT (declared) ${id} ${d}  [behaviour unchanged; structural pin ${pin}]"; EQUIV=$((EQUIV+1))
    else echo "  *** DECLARATION WRONG ${id} ${d}  [behavioural kill: ${hit:-none}; pin ${pin}]"; SURV=$((SURV+1)); fi
}
SEL="$*"
sel() { [ -z "${SEL}" ] && return 0; case " ${SEL} " in *" $1 "*) return 0;; esac; return 1; }
H=src/hal/rpi4/am_fb_rpi4.h; C=src/hal/rpi4/am_fb_rpi4.c; M=src/hal/rpi4/main.c; G=src/hal/rpi4/config.txt
ALL="FH INIT PANEL CLEAN REP HASH DET PCHK CFG SPELL"

sel M0 && { fresh; verdict M0 "no edit" ${ALL}; }
sel MT1 && { fresh; edit $H 1 '    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_FIRST_LINE : AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE;' '    return AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE;'; verdict MT1 "first line 44 kept on the tall frame" FH; }
sel MT2 && { fresh; editn $C 1 1 '    fl = am_fb_rpi4_first_line(fb);
    nl = am_fb_rpi4_lines(fb);
    tall = am_fb_rpi4_tall(fb);' '    fl = am_fb_rpi4_first_line(fb) - 1u;
    nl = am_fb_rpi4_lines(fb);
    tall = am_fb_rpi4_tall(fb);'; verdict MT2 "first line 28" FH; }
sel MT2b && { fresh; editn $C 1 1 '    fl = am_fb_rpi4_first_line(fb);
    nl = am_fb_rpi4_lines(fb);
    tall = am_fb_rpi4_tall(fb);' '    fl = am_fb_rpi4_first_line(fb) + 1u;
    nl = am_fb_rpi4_lines(fb);
    tall = am_fb_rpi4_tall(fb);'; verdict MT2b "first line 30" FH; }
sel MT3 && { fresh; editn $C 1 1 '    nl = am_fb_rpi4_lines(fb);
    tall = am_fb_rpi4_tall(fb);' '    nl = am_fb_rpi4_lines(fb) - am_fb_rpi4_tall(fb);
    tall = am_fb_rpi4_tall(fb);'; verdict MT3 "lines 283 on the tall frame (line 312 dropped)" FH; }
sel MT4 && { fresh; edit $C 1 '    if (win_row > nl || (win_row == nl && (tail == 0u || tall))) {' '    if (win_row > nl || (win_row == nl && tail == 0u)) {'; verdict MT4 "a tail-only row on the tall frame (row 313 writes line 312's tail)" FH; }
sel MT5 && { fresh; editn $C 1 1 '    win_row = (uint32_t)(line->vpos - fl);
    first = am_fb_rpi4_pres_first(fb);' '    win_row = (uint32_t)(line->vpos - AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE);
    first = am_fb_rpi4_pres_first(fb);'; verdict MT5 "row rule 2 (v - 44) on the tall frame" FH; }
sel MT6 && { fresh; edit $C 1 '    if (line->vpos < fl) {
        return;
    }
    win_row = (uint32_t)(line->vpos - fl);
    first = am_fb_rpi4_pres_first(fb);
    head = am_fb_rpi4_head_cols(fb);
    tail = am_fb_rpi4_tail_cols(fb);
    if (win_row > nl || (win_row == nl && (tail == 0u || tall))) {' '    if (line->vpos < fl && !(tall && line->vpos == 0u)) {
        return;
    }
    win_row = (tall && line->vpos == 0u) ? nl : (uint32_t)(line->vpos - fl);
    first = am_fb_rpi4_pres_first(fb);
    head = am_fb_rpi4_head_cols(fb);
    tail = am_fb_rpi4_tail_cols(fb);
    if (win_row > nl || (win_row == nl && (tail == 0u || (tall && line->vpos != 0u)))) {'; verdict MT6 "line 312's tail written from the next field's row 0 (the wrap accepted)" FH; }
sel MT7 && { fresh; edit $C 1 '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {' '    if (tall && win_row == 0u) {
        uint32_t rr;
        for (rr = 2u * nl; rr < fb->height && rr < AM_FB_RPI4_TALL_HEIGHT; rr++) {
            for (x = 0u; x < fb->width; x++) {
                *(volatile uint32_t *)((volatile uint8_t *)fb->base + back_off + (uintptr_t)rr * fb->pitch + (uintptr_t)x * 4u) = 0u;
            }
        }
    }
    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {'; verdict MT7 "the black rows 568..571 written (a clear on arrival)" FH; }
sel MT8 && { fresh; edit $C 1 '            uint32_t nt = tail;
            uint32_t nu;' '            uint32_t nt = tail + (tall ? am_fb_rpi4_pres_cols(fb) - head - tail : 0u);
            uint32_t nu;'; verdict MT8 "the pad written on the tall frame (the tail runs to the frame's width)" FH CLEAN; }
sel MT9 && { fresh; edit $C 1 '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {' '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (tall && win_row + 1u == nl && tail != 0u && top + 1u < fb->height) {
        for (x = head; x < head + tail && x < fb->width; x++) {
            *(volatile uint32_t *)((volatile uint8_t *)fb->base + back_off + (uintptr_t)top * fb->pitch + (uintptr_t)x * 4u) = 0u;
            *(volatile uint32_t *)((volatile uint8_t *)fb->base + back_off + (uintptr_t)(top + 1u) * fb->pitch + (uintptr_t)x * 4u) = 0u;
        }
    }
    if (top + (woven ? 0u : 1u) >= fb->height) {'; verdict MT9 "line 312's tail written black eagerly at row 312's arrival" FH; }
sel MT10 && { fresh; edit $C 1 '    fb->tall = am_fb_rpi4_tall_for_height(fb->height);' '    fb->tall = am_fb_rpi4_tall_for_height(am_fb_rpi4_req_height(g_req_rung));'; verdict MT10 "tall derived from the REQUEST, not the granted height" INIT PCHK; }
sel MT11 && { fresh; edit $C 1 '    return (granted_h >= AM_FB_RPI4_TALL_HEIGHT) ? 1u : 0u;' '    return (granted_h > AM_FB_RPI4_TALL_HEIGHT) ? 1u : 0u;'; verdict MT11 "tall_for_height with > for >= (a 572 grant not tall)" FH INIT; }
sel MT12 && { fresh; edit $H 1 '    return (fb->tall == 1u) ? 1u : 0u;' '    return (fb->tall != 0u) ? 1u : 0u;'; verdict MT12 "tall = any nonzero value (no snap)" FH; }
sel MT13 && { fresh; edit $C 1 '    if (rung == 3u && virt_rows == AM_FB_RPI4_TALL_ROWS) {' '    if (rung == 3u && virt_rows == AM_FB_RPI4_TALL_ROWS && ev != AM_FB_EV_UNDERGRANT) {'; verdict MT13 "request_next: (3) + UNDERGRANT -> none" FH INIT; }
sel MT14 && { fresh; edit $C 1 '        g = 2u;
        r = AM_FB_RPI4_WIDE_ROWS;' '        g = (ev == AM_FB_EV_REFUSED) ? 1u : 2u;
        r = AM_FB_RPI4_WIDE_ROWS;'; verdict MT14 "request_next: (3) + REFUSED -> (1, ...)" FH INIT; }
sel MT14b && { fresh; edit $C 1 '        g = 2u;
        r = AM_FB_RPI4_WIDE_ROWS;' '        g = (ev == AM_FB_EV_REFUSED) ? 0u : 2u;
        r = (ev == AM_FB_EV_REFUSED) ? AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT : AM_FB_RPI4_WIDE_ROWS;'; verdict MT14b "request_next: (3) + REFUSED -> (0, ...)" FH INIT; }
sel MT15 && { fresh; edit $C 1 '        g = 1u;
        r = AM_FB_RPI4_WIDE_ROWS;' '        g = (ev == AM_FB_EV_REFUSED) ? 3u : 1u;
        r = (ev == AM_FB_EV_REFUSED) ? AM_FB_RPI4_TALL_ROWS : AM_FB_RPI4_WIDE_ROWS;'; verdict MT15 "request_next: (2) + REFUSED retried at the tall rung" FH; }
sel MT16 && { fresh; edit $C 1 '        uint32_t n = (granted_virt_h != 0u && fb->height != 0u) ? granted_virt_h / fb->height : 0u;' '        uint32_t n = (granted_virt_h != 0u && fb->height != 0u) ? granted_virt_h / AM_FB_RPI4_REQ_HEIGHT : 0u;'; verdict MT16 "N = granted rows / 512 (the constant)" INIT FH; }
sel MT17 && { fresh; editn $C 2 1 '             ? (uintptr_t)fb->fc.d * (uintptr_t)fb->height * (uintptr_t)fb->pitch' '             ? (uintptr_t)fb->fc.d * (uintptr_t)AM_FB_RPI4_REQ_HEIGHT * (uintptr_t)fb->pitch'; verdict MT17 "the draw buffer's offset k x 512" FH; }
sel MT18 && { fresh; edit $C 1 '    fb_clean_lines((uintptr_t)fb->base + back_off,
                   (uintptr_t)am_fb_rpi4_clean_rows(fb) * (uintptr_t)fb->pitch);' '    fb_clean_lines((uintptr_t)fb->base + back_off,
                   (uintptr_t)AM_FB_RPI4_REQ_HEIGHT * (uintptr_t)fb->pitch);'; verdict MT18 "the clean sized by 512 rows" CLEAN; }
sel MT19 && { fresh; edit $H 1 '    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES + (am_fb_rpi4_tail_cols(fb) ? 1u : 0u);' '    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_LINES + 1u : AM_CHIPSET_PAL_STD_WINDOW_LINES + (am_fb_rpi4_tail_cols(fb) ? 1u : 0u);'; verdict MT19 "the copy range (29, 285, ...) on tall" FH; }
sel MT19b && { fresh; edit $H 1 '    return am_fb_rpi4_first_line(fb);' '    return AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE;'; verdict MT19b "the copy range (44, 284, ...) on tall" FH DET; }
sel MT20 && { fresh; edit $M 1 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb),' 'guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, AM_CHIPSET_PAL_STD_WINDOW_LINES + 1u,'; verdict MT20 "main.c's copy range left at (44, 257, 0, 908) on tall" PCHK SPELL; }
sel MT21 && { fresh; edit $H 1 '    return am_fb_rpi4_tall(fb) ? AM_FB_PANEL_TOP_TALL : AM_FB_PANEL_TOP;' '    return AM_FB_PANEL_TOP;'; verdict MT21 "the panel top 120 on tall" PANEL; }
sel MT22 && { fresh; edit $H 1 '    return am_fb_rpi4_tall(fb) ? AM_FB_PANEL_TOP_TALL : AM_FB_PANEL_TOP;' '    return AM_FB_PANEL_TOP_TALL;'; verdict MT22 "the panel top 150 on the 512 frame" PANEL FH; }
sel MT23 && { fresh; edit $C 1 '(uintptr_t)((top - am_fb_rpi4_panel_top(fb)) >> 1)' '(uintptr_t)((top - AM_FB_PANEL_TOP) >> 1)'; verdict MT23 "the panel's source row computed from AM_FB_PANEL_TOP" PANEL; }
sel MT24 && { fresh; edit $C 1 '                fb->geom_wide_nbuf = fc_n;' '                fb->geom_wide_nbuf = fc_n;
                fb->geom_tall = 2u;'; verdict MT24 "geom_tall overwritten by the second cause" INIT; }
sel MT25 && { fresh; edit $C 1 '                fb->geom_tall_virt_h = fb->fc_virt_h;' ''; verdict MT25 "geom_tall_virt_h not saved before the jump" INIT; }
sel MT26 && { fresh; edit $C 1 '    fb->height = (granted_h != 0u) ? granted_h : am_fb_rpi4_req_height(g_req_rung);' '    fb->height = (granted_h != 0u) ? granted_h : AM_FB_RPI4_TALL_HEIGHT;'; verdict MT26 "the zero-height readback defaults to TALL_HEIGHT" INIT; }
sel MT27 && { fresh; edit $C 1 '    g_req_rung = FB_FIRST_RUNG;' '    g_req_rung = (g_req_rung == 0u) ? FB_FIRST_RUNG : g_req_rung;'; verdict MT27 "g_req_rung not reset to 3 at the top of init" INIT; }
sel MT28 && { fresh; edit $C 1 '" has no tail: no row follows it in its field; vertical blanking above line "' '" has no tail; vertical blanking above line "'; verdict MT28 "a boot-line literal edited" FH INIT; }
sel MT28b && { fresh; edit $C 1 '    puts(", height=");
    putu(fb->height);' '    puts(", height=");
    putu(tall ? AM_FB_RPI4_TALL_HEIGHT : AM_FB_RPI4_REQ_HEIGHT);'; verdict MT28b "the granted height printed from a constant" FH INIT; }
sel MT28c && { fresh; edit $C 1 '        if (fb->geom_tall != 0u) {
            puts("): ");' '        if (fb->geom_fallback != 0u) {
            puts("): ");'; verdict MT28c "the WIDE form chosen from the 512 rung's cause alone" FH INIT; }
sel MT29 && { fresh; editn $M 2 2 '    fl = am_fb_rpi4_first_line(fb);
    nl = am_fb_rpi4_lines(fb);' '    fl = AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE; (void)am_fb_rpi4_first_line;
    nl = am_fb_rpi4_lines(fb);'; verdict MT29 "lut_on_line keeps the old first line" REP; }
sel MT29b && { fresh; editn $M 2 1 '    if (win_row > nl || (win_row == nl && (tail == 0u || am_fb_rpi4_tall(fb)))) {' '    if (win_row > AM_CHIPSET_PAL_STD_WINDOW_LINES || (win_row == AM_CHIPSET_PAL_STD_WINDOW_LINES && (tail == 0u || am_fb_rpi4_tall(fb)))) {'; verdict MT29b "efficient_on_line keeps the old crop (256 lines)" REP; }
sel MT30 && { fresh; python3 - <<'PY'
import os
p = os.path.join(os.environ['W'], 't/src/hal/rpi4/am_fb_rpi4.c'); t = open(p, encoding='utf-8').read()
tap = '#ifdef AM_CORES_FRAME_HASH\n    /* R0542 (ADR-0081 D8.4, RATIFIED by Francesco 2026-10-12): the frame hash of the H and W images, the FIRST statement'
i = t.index(tap); j = t.index('#endif\n', i) + len('#endif\n')
blk = t[i:j]; t = t[:i] + t[j:]
a = '    if (line->vpos < fl) {\n        return;\n    }\n'
assert t.count(a) == 1
k = t.index(a) + len(a)
t = t[:k] + blk + t[k:]
open(p, 'w', encoding='utf-8').write(t)
PY
verdict MT30 "the hash tap moved after the vpos test" HASH PCHK; }
sel MT31 && { fresh; edit $G 1 'max_framebuffer_height=1500
' ''; verdict MT31 "the config line removed" CFG; }
sel MT31b && { fresh; edit $G 1 'max_framebuffer_height=1500' 'max_framebuffer_height=1499'; verdict MT31b "max_framebuffer_height=1499" CFG; }
sel MT31c && { fresh; edit $G 1 'max_framebuffer_height=1500' 'max_framebuffer_height=1000'; verdict MT31c "max_framebuffer_height=1000" CFG; }
sel MT32 && { fresh; edit $C 1 '        fb->fc_rows_after_marker[fb->fc.d]++;' '        if (line->vpos != AM_FB_RPI4_FIELD_LINES_LONG - 1u) {
            fb->fc_rows_after_marker[fb->fc.d]++;
        }'; verdict MT32 "fc_rows_after_marker not incremented at vpos 312" FH; }
sel MT32b && { fresh; edit $C 1 '        fb->fc_rows_after_marker[fb->fc.d]++;' '        fb->fc_rows_after_marker[fb->fc.d] += (line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 1u) ? 2u : 1u;'; verdict MT32b "fc_rows_after_marker incremented twice at vpos 312" FH; }
sel MT33 && { fresh; edit $C 1 '        uint32_t ttop = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);' '        uint32_t ttop = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);'; verdict MT33 "the tail target at line v+1 (a vertical off-by-one)" FH; }
sel MT33b && { fresh; edit $C 1 '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {' '    top = (win_row - 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {'; verdict MT33b "the head at line v-1 (a vertical off-by-one)" FH; }
sel MT34 && { fresh; edit $C 1 '    if (tail != 0u && win_row != 0u) {
        uint32_t ttop = (win_row - 1u) * 2u' '    static uint32_t r0581_prev = 0xFFFFu;
    uint32_t r0581_skip = (line->vpos != r0581_prev + 1u);
    r0581_prev = line->vpos;
    if (tail != 0u && win_row != 0u && !r0581_skip) {
        uint32_t ttop = (win_row - 1u) * 2u'; verdict MT34 "the sink keeps a previous-vpos word" FH; }
sel MT35 && { fresh; edit $C 1 '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {' '    top = win_row * 2u + (woven ? ((tall && win_row + 1u == nl) ? 1u : (fb->field_parity & 1u)) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {'; verdict MT35 "woven line 312 written at row 567 (parity ignored)" FH; }
sel MT36 && { fresh; edit $H 1 '    return (fb->tall == 1u) ? 1u : 0u;' '    return (fb->tall == 1u && fb->margin_periods == AM_FB_RPI4_PRES_MARGIN_PERIODS) ? 1u : 0u;'; verdict MT36 "a vertical mode that depends on the margin" INIT FH; }
sel MT37 && { fresh; edit $C 1 '    if (fb->fc_nbuf < AM_FB_RPI4_FC_NMIN
        || (g_req_rung == 3u && !am_fb_rpi4_tall_for_height(fb->height))) {' '    if (fb->fc_nbuf < AM_FB_RPI4_FC_NMIN) {'; verdict MT37 "the rung-3 height test removed" INIT; }
sel MT38 && { fresh; edit $C 1 '    if (tall && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u) {' '    if (tall && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u && (fb->field_parity & 1u)) {'; verdict MT38 "the black keyed on fb->field_parity (revision 2's rule)" FH; }
sel MT39a && { fresh; edit $C 1 '    if (tall && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u) {' '    if (line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u) {'; equivalent MT39a "the black written on the 512 frames (the tall test dropped)" FH CLEAN REP -- PCHK; }
sel MT39b && { fresh; edit $C 1 '        uint32_t btop = (win_row + 1u) * 2u + (woven ? (fb->field_parity & 1u) : 0u);' '        uint32_t btop = (win_row + 1u) * 2u;'; verdict MT39b "the black of line 312 into the wrong woven row (parity ignored)" FH; }
sel MT39c && { fresh; edit $C 1 '        uint32_t ttop = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);          /*' '        uint32_t ttop = win_row * 2u + (woven ? 1u - (fb->field_parity & 1u) : 0u);          /*'; verdict MT39c "the black of line 311's tail into the other parity's row" FH; }
sel MT40 && { fresh; edit $H 1 '    return am_fb_rpi4_tall(fb) ? 2u * AM_FB_RPI4_TALL_LINES : fb->height;' '    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_HEIGHT : fb->height;'; verdict MT40 "the clean extended to the black rows" CLEAN; }
sel MT40b && { fresh; edit $H 1 '    return am_fb_rpi4_tall(fb) ? 2u * AM_FB_RPI4_TALL_LINES : fb->height;' '    return am_fb_rpi4_tall(fb) ? 2u * AM_FB_RPI4_TALL_LINES - 2u : fb->height;'; verdict MT40b "the clean cut at a row below 568" CLEAN; }
sel MT41 && { fresh; edit $C 1 '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height) {' '    top = win_row * 2u + (woven ? (fb->field_parity & 1u) : 0u);
    if (top + (woven ? 0u : 1u) >= fb->height || (tall && win_row + 1u == nl)) {'; verdict MT41 "the black written but row 312 not overwriting it" FH; }
echo "mutants: ${KILLED} killed, ${EQUIV} declared equivalent, ${SURV} survived (or M0 failed, or a declaration wrong), ${ERR} script errors, of ${TOTAL} runs"
[ "${SURV}" -eq 0 ] && [ "${ERR}" -eq 0 ] && echo "R0581 mutants: ALL KILLED (equivalents as declared), M0 PASSES" && exit 0
echo "R0581 mutants: FAILED"; exit 1
