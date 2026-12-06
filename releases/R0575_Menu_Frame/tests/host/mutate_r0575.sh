#!/usr/bin/env bash
# mutate_r0575.sh - R0575's mutants (specs/menu_frame.txt 14.7): each applies ONE change to a scratch copy of src/hal/rpi4 and requires a named test to FAIL (run_fr_tests.sh, which builds the new tests
# against the scratch tree through R0550_SRC, or R0564's run_panel_tests.sh for T-FR-LINE and the non-EXT draw shape). Usage: bash mutate_r0575.sh [repo-root]   exit 0 iff every mutant is killed.
set -u
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)}"
export TMPDIR="${TMPDIR:-/tmp}"
W="$(mktemp -d "${TMPDIR}/r0575_mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
T="${ROOT}/releases/R0575_Menu_Frame/tests/host"
kill=0; surv=0; total=0; na=0
fresh() { rm -rf "${W}/src"; cp -r "${ROOT}/src/hal/rpi4" "${W}/src"; }
edit() {   # edit <file> <old> <new> [count]  (the pattern must occur exactly `count` times, default 1)
    python3 - "$W/src/$1" "$2" "$3" "${4:-1}" <<'PY'
import sys
p, old, new, cnt = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
s = open(p).read()
if s.count(old) != cnt:
    sys.exit('pattern occurs %d times, wanted %d: %r' % (s.count(old), cnt, old[:70]))
open(p, 'w').write(s.replace(old, new))
PY
}
M() {   # M <name> <which>   which: fr (run_fr_tests.sh), panel (R0564's run_panel_tests.sh), both
    local name="$1" which="$2" killed=0 by=""
    total=$((total + 1))
    if [ "${which}" != panel ]; then R0550_SRC="${W}/src" bash "${T}/run_fr_tests.sh" > "${W}/out.fr" 2>&1 || { killed=1; by="run_fr_tests: $(grep -m1 -E '\[FAIL\]|error' "${W}/out.fr" | cut -c1-90)"; }; fi
    if [ "${killed}" = 0 ] && [ "${which}" != fr ]; then R0550_SRC="${W}/src" bash "${ROOT}/releases/R0564_Disk_Menu/tests/host/run_panel_tests.sh" > "${W}/out.panel" 2>&1 || { killed=1; by="run_panel_tests: $(grep -m1 -E '\[FAIL\]|error' "${W}/out.panel" | cut -c1-90)"; }; fi
    if [ "${killed}" = 1 ]; then kill=$((kill + 1)); echo "  [KILLED] ${name}  <- ${by}"; else surv=$((surv + 1)); echo "  [SURVIVED] ${name}"; fi
}
H=am_fb_rpi4.h; C=am_fb_rpi4.c; MH=am_disk_menu.h; MC=am_disk_menu.c
fresh; edit $H "#define AM_FB_PANEL_BORDER   2u" "#define AM_FB_PANEL_BORDER   1u"; M "M1 AM_FB_PANEL_BORDER 1 (the assert)" fr
fresh; edit $H "#define AM_FB_PANEL_MARGIN   6u" "#define AM_FB_PANEL_MARGIN   4u"; M "M2 AM_FB_PANEL_MARGIN 4 (the assert)" fr
fresh; edit $H "#define AM_FB_PANEL_TOP      120u" "#define AM_FB_PANEL_TOP      128u"; M "M3 AM_FB_PANEL_TOP 128 (the assert and T-FR-GEOM)" fr
fresh; edit $H "#define AM_FB_PANEL_FRAME    AM_FB_PANEL_FG" "#define AM_FB_PANEL_FRAME    AM_FB_PANEL_BAR"; M "M4 the frame in the bar's colour (the literal pin)" fr
fresh; edit $H "#define AM_FB_PANEL_FRAME    AM_FB_PANEL_FG" "#define AM_FB_PANEL_FRAME    AM_FB_PANEL_BG"; M "M5 the frame in the background colour" fr
fresh; edit $H "#define AM_FB_PANEL_TOP      120u" "#define AM_FB_PANEL_TOP      121u"; M "M24 AM_FB_PANEL_TOP odd (the assert)" fr
fresh; edit $H "#define AM_FB_PANEL_BORDER   2u" "#define AM_FB_PANEL_BORDER   3u"; M "M31 AM_FB_PANEL_BORDER 3 (odd: a stored row is two rows)" fr
fresh; edit $H "#define AM_FB_PANEL_COLS     78u" "#define AM_FB_PANEL_COLS     77u"; M "M32 AM_FB_PANEL_COLS 77 (the width assert)" fr
fresh; edit $H "#define AM_FB_PANEL_MARGIN   6u" "#define AM_FB_PANEL_MARGIN   5u"; M "M33 AM_FB_PANEL_MARGIN 5" fr
fresh; edit $H "#define AM_FB_PANEL_TEXT_H   256u" "#define AM_FB_PANEL_TEXT_H   240u"; M "M34 AM_FB_PANEL_TEXT_H 240" fr
fresh; edit $C "if (r == 0u) {
        fb_panel_frame_rows(buf, 0u, AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_MARGIN / 2u);" "if (r == 0u) {
        fb_panel_frame_rows(buf, 0u, 0u, AM_FB_PANEL_MARGIN / 2u);" 2; M "M6 text row 0 omits the top border row" both
fresh; edit $C "        fb_panel_frame_rows(buf, AM_FB_PANEL_IDX_H - AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_BORDER / 2u, 0u);" "        (void)0;" 2; M "M7 text row 15 omits the bottom border row" both
fresh; edit $C "            d[x] = AM_FB_PANEL_BG;
        }
        fb_panel_side_cols(d);
    }
}" "            d[x] = AM_FB_PANEL_BG;
        }
    }
}"; M "M8 the margin rows without their border columns" both
fresh; edit $C "        d[AM_FB_PANEL_W - 1u - x] = AM_FB_PANEL_FRAME;" "        (void)0;"; M "M9 the right border columns omitted" both
fresh; edit $C "        d[x] = AM_FB_PANEL_FRAME;
        d[AM_FB_PANEL_W - 1u - x]" "        d[AM_FB_PANEL_W - 1u - x]"; M "M10 the left border columns omitted" both
fresh; edit $C "        d[x] = AM_FB_PANEL_BG;
        d[AM_FB_PANEL_W - 1u - x] = AM_FB_PANEL_BG;" "        d[x] = AM_FB_PANEL_FRAME;
        d[AM_FB_PANEL_W - 1u - x] = AM_FB_PANEL_BG;"; M "M11 a margin column written as the frame" both
fresh; edit $C "d[AM_FB_PANEL_PAD + c * AM_FB_PANEL_CELL_W + k]" "d[c * AM_FB_PANEL_CELL_W + k]" 2; M "M12 the text at column 0 (the margin lost)" both
fresh; edit $C "        fb_panel_side_cols(d);
        if (attr == AM_FB_PANEL_ATTR_RULE) {" "        fb_panel_side_cols(d);
        if (attr == AM_FB_PANEL_ATTR_BAR) { d[AM_FB_PANEL_BORDER] = AM_FB_PANEL_BAR; }
        if (attr == AM_FB_PANEL_ATTR_RULE) {" 2; M "M13 a bar row painting into the margin" both
fresh; edit $C "for (c = 0u; c < AM_FB_PANEL_TEXT_W; c++) {
                d[AM_FB_PANEL_PAD + c] = v;" "for (c = 0u; c < AM_FB_PANEL_W; c++) {
                d[AM_FB_PANEL_PAD + c] = v;" 2; M "M14 a rule row painting over the margin" both
fresh; edit $MH "#define AM_DM_COLS               78u" "#define AM_DM_COLS               80u"; M "M15 AM_DM_COLS left 80 with AM_FB_PANEL_COLS 78 (the host twin of main.c's assert)" fr
fresh; python3 - "$W/src/$MC" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read(); a="dm_put_dec_right(out, AM_DM_COUNT_LAST,"
i=s.index(a); s=s[:i]+"dm_put_dec_right(out, 78u,"+s[i+len(a):]; open(p,'w').write(s)
PY
M "M16 the count's right edge left at 78 in the first composer shape (EXT)" fr
fresh; python3 - "$W/src/$MC" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read(); a="dm_put_dec_right(out, AM_DM_COUNT_LAST,"
i=s.rindex(a); s=s[:i]+"dm_put_dec_right(out, 78u,"+s[i+len(a):]; open(p,'w').write(s)
PY
M "M17 the same in the non-EXT shape" fr
fresh; edit $MC "at = dm_put(out, at, name, room - 1u);" "at = dm_put(out, at, name, room);"; M "M18 the cut rule off by one" fr
fresh; edit $MC "        dm_put3(out, \"  \", dm_entry(n, idx), \"\");" "        dm_put3(out, \"   \", dm_entry(n, idx), \"\");"; M "M19 a list row's name column 3 (non-EXT shape)" fr
fresh; edit $MC "    (void)dm_put(out, at, post, AM_DM_COLS);" "    if (lp + ln + lq <= AM_DM_COLS) { (void)dm_put(out, at, post, AM_DM_COLS); }"; M "M20 the mark dropped by the cut" fr
fresh; edit $C "for (c = 0u; c < AM_FB_PANEL_COLS; c++) {
            uint8_t bits" "for (c = 0u; c < 80u; c++) {
            uint8_t bits" 2; M "M21 the renderer's cell loop at a literal 80" both
fresh; edit $C ">= AM_FB_PANEL_H) {
        return;   /* not a panel row */" ">= 256u) {
        return;   /* not a panel row */"; M "M22 the line function's H spelled 256" panel
fresh; edit $C "    px0 = (cols - AM_FB_PANEL_W) / 2u;
    src =" "    px0 = (cols - 656u) / 2u;
    src ="; M "M23 px0 computed for 656" panel
fresh; edit $C "    if (r == AM_FB_PANEL_ROWS - 1u) {" "    dst[(uintptr_t)AM_FB_PANEL_ROWPX * AM_FB_PANEL_W] = 0u;
    if (r == AM_FB_PANEL_ROWS - 1u) {" 2; M "M25 a text row's draw writing a byte past its owned index rows" both
fresh; edit $C "for (i = 0u; i < AM_FB_PANEL_COLS; i++) {
        if (p->cell[text_row][i] != cells[i]) {" "for (i = 0u; i < 80u; i++) {
        if (p->cell[text_row][i] != cells[i]) {" 2; M "M27 set_row copying 80 cells into the 78-wide array" fr
# R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-8.3, specs/full_height.txt): the fit test reads the frame's own
# panel top, am_fb_rpi4_panel_top(fb) (120 on the 512 frames, 150 on the tall frame); the mutant is the same >= to > on the moved text.
# Was: "&& fb->height >= AM_FB_PANEL_TOP + AM_FB_PANEL_H);" -> "&& fb->height > AM_FB_PANEL_TOP + AM_FB_PANEL_H);"
fresh; edit $C "&& fb->height >= am_fb_rpi4_panel_top(fb) + AM_FB_PANEL_H);" "&& fb->height > am_fb_rpi4_panel_top(fb) + AM_FB_PANEL_H);"; M "M28 fits tests height > TOP + H instead of >=" fr
fresh; edit $C "    if (r == 0u) {
        fb_panel_frame_rows(buf, 0u, AM_FB_PANEL_BORDER / 2u, AM_FB_PANEL_MARGIN / 2u);
    }" "" 2; M "M29 text row 0 owning only its own 8 index rows (the top frame never drawn)" both
fresh; edit $C "    p->stale[0] = 0xFFFFu;
    p->stale[1] = 0xFFFFu;
    p->want = 1u;" "    p->stale[0] = 0xFFFFu;
    p->stale[1] = 0u;
    p->want = 1u;"; M "M30 am_fb_panel_show not marking both stale masks full" fr
echo "  [N/A] M26 (a span accepted with c1 = 79 and drawn in the margin): the renderer has no span clamp to mutate, and the composer never produces c1 > 78 (T-FR-ROWS (b), (c) read every span against the pinned composer's)"
echo "mutate_r0575: ${total} mutants, ${kill} killed, ${surv} survived (M26 not applicable)"
[ "${surv}" -eq 0 ] && { echo "mutate_r0575: PASS"; exit 0; } || { echo "mutate_r0575: FAIL"; exit 1; }
