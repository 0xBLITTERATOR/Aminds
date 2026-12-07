#!/usr/bin/env bash
#
# check_display_window_spelling.sh
#
# R0461 (ADR-0058 D6.8, RATIFIED 2026-09-12) - THE WINDOW HAS ONE
# SPELLING.
#
# ADR-0058 presents a FIXED rectangle: the standard PAL display window,
# periods 258..897 and lines 44..299. Those four numbers are machine
# semantics consumed by the platform layer, so ADR-0037 D3's
# single-spelling rule crosses the layer boundary with them: they are
# authored once, in include/aminds/am_chipset.h, with the AHRM citation
# attached, and every consumer names the constant.
#
# A second spelling would not fail a build or a test - it would simply
# drift, and the drift would be a rectangle one pixel off the window,
# which is exactly the defect D7 asks to be prevented rather than
# photographed. This script is the prevention, in the style of
# tests/check_bus_discipline.sh and tests/check_pmu_confinement.sh:
# a fact that is easy to keep true is also easy to break silently.
#
# It makes four checks.
#   (1) Each of the four constants is #defined EXACTLY ONCE in the tree,
#       and in include/aminds/am_chipset.h.
#   (2) The AHRM citation is attached to that block (Manifest 6.4: the
#       numbers are sourced where they are authored, not elsewhere).
#   (3) No source file spells a window number as a bare literal.
#       Comments are stripped first, so PROSE about the window - which
#       must be free to say "258" - is not a violation. This is the
#       lesson of R0460's quote verifier, which passed on its own
#       header until it was made comment-blind.
#   (4) Each of the three display sinks that implement the crop names
#       all four constants. A sink re-written with private arithmetic
#       loses a reference here even if it uses no banned literal.
set -u
ROOT="${DWS_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"   # R0579: DWS_ROOT names a scratch tree (the --selftest below); unset, this repository
SELF="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/$(basename "${BASH_SOURCE[0]}")"
HDR="include/aminds/am_chipset.h"
FAIL=0

echo "=== Checking the PAL display window has ONE spelling (R0461, ADR-0058 D6.8) ==="

# (1) one definition each, in the shared machine header.
for C in AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD \
         AM_CHIPSET_PAL_STD_WINDOW_PERIODS \
         AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE \
         AM_CHIPSET_PAL_STD_WINDOW_LINES ; do
    HITS=$(cd "${ROOT}" && grep -rlE "^[[:space:]]*#[[:space:]]*define[[:space:]]+${C}\b" \
             --include='*.c' --include='*.h' --include='*.S' src include releases 2>/dev/null \
           | sort)
    N=$(printf '%s' "${HITS}" | grep -c . || true)
    if [ "${N}" -ne 1 ] || [ "${HITS}" != "${HDR}" ]; then
        echo "  [FAIL] ${C} is defined ${N} time(s) [${HITS}] - it belongs once, in ${HDR}"
        FAIL=1
    fi
done

# (2) the citation travels with the numbers.
if ! sed -n '/THE STANDARD PAL DISPLAY WINDOW/,/AM_CHIPSET_PAL_STD_WINDOW_LINES/p' \
        "${ROOT}/${HDR}" | grep -q 'AHRM'; then
    echo "  [FAIL] the window block in ${HDR} carries no AHRM citation (Manifest 6.4)"
    FAIL=1
fi

# (3) no bare literal anywhere in the sources. gcc -fpreprocessed -dD -E
#     -P removes comments and keeps directives, so the four #define
#     lines are the only legitimate appearance and are excluded by name.
#     Integer suffixes are part of the pattern: 258u must not slip past.
BANNED='258|897|299|640'
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    OUT=$(gcc -fpreprocessed -dD -E -P -x c "${f}" 2>/dev/null \
          | grep -vE '^[[:space:]]*#[[:space:]]*define[[:space:]]+AM_CHIPSET_PAL_STD_WINDOW_' \
          | grep -nE "(^|[^0-9A-Za-z_.])(${BANNED})[uUlL]*([^0-9A-Za-z_]|$)" || true)
    if [ -n "${OUT}" ]; then
        echo "  [FAIL] ${rel} spells a window number as a literal:"
        printf '         %s\n' ${OUT}
        FAIL=1
    fi
done < <(find "${ROOT}/src" "${ROOT}/include" -name '*.c' -o -name '*.h')

# (4) every sink that crops names every constant.
# [Amended in place by R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt section 4), dated
#  2026-12-04: since R0550 the sinks crop HORIZONTALLY through the helpers of am_fb_rpi4.h (which name FIRST_PERIOD and PERIODS), and main.c named those two
#  only in R0550's static asserts, which A5 re-derives (VA-4.4). main.c is therefore held to the VERTICAL crop here (FIRST_LINE, LINES: its sinks' own
#  arithmetic) and to the helpers in (4b); am_fb_rpi4.c still names all four. Was: all four in both files.]
# [Amended in place by R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
#  specs/full_height.txt revision 3, section 3 T-TSPELL, section 4), dated 2026-12-06. R0581: A6 replaced this rule. The VERTICAL crop now goes through
#  the frame's helpers am_fb_rpi4_first_line() / am_fb_rpi4_lines() of am_fb_rpi4.h (lines 29..312 on the tall frame, the model's 44 / 256 on the 512
#  frames), which name AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE and _LINES; am_fb_rpi4.c keeps naming FIRST_PERIOD and PERIODS (the horizontal crop and
#  the boot line), and the header must name FIRST_LINE and LINES inside those two helpers. The replica count (>= 4 references to FIRST_LINE in main.c)
#  becomes: each of the three sinks names am_fb_rpi4_first_line( and am_fb_rpi4_lines( (check (4c) below). Was: am_fb_rpi4.c named all four constants,
#  main.c FIRST_LINE and LINES, and main.c held >= 4 references to FIRST_LINE.]
for f in src/hal/rpi4/am_fb_rpi4.c ; do
    for C in FIRST_PERIOD PERIODS ; do
        if ! grep -q "AM_CHIPSET_PAL_STD_WINDOW_${C}" "${ROOT}/${f}"; then
            echo "  [FAIL] ${f} does not name AM_CHIPSET_PAL_STD_WINDOW_${C}"
            FAIL=1
        fi
    done
done
for hp in "am_fb_rpi4_first_line:AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE" "am_fb_rpi4_lines:AM_CHIPSET_PAL_STD_WINDOW_LINES" ; do
    h="${hp%%:*}"; C="${hp#*:}"
    if ! awk -v n="${h}" 'index($0, "static inline uint32_t " n "(") == 1 {p=1} p {print} p && /^}$/ {exit}' "${ROOT}/src/hal/rpi4/am_fb_rpi4.h" | grep -q "${C}"; then
        echo "  [FAIL] src/hal/rpi4/am_fb_rpi4.h: the helper ${h}() does not name ${C}"
        FAIL=1
    fi
done

# ---------------------------------------------------------------------------------------------------------------------------------------
# R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"; A3.D10; specs/presented_area.md 3, 5.1):
# THE PRESENTED RECTANGLE HAS ONE SPELLING TOO. The four AM_CHIPSET_PAL_STD_WINDOW_* above stay the model's (checks 1-4 are kept as written);
# the rectangle (the standard window plus node006F's eight lores pixels each side) is the platform's, authored once in src/hal/rpi4/am_fb_rpi4.h.
#   (1b) each of AM_FB_RPI4_PRES_BORDER_LORES / _MARGIN_PERIODS / _FIRST_PERIOD / _PERIODS is #defined exactly once, in that header.
#   (2b) the node006F citation travels with the block.
#   (3b) no source spells a rectangle number as a bare literal (comment-blind; the new definitions are not literals).
#   (4b) the shipped sink and main.c name the helpers (am_fb_rpi4_pres_first, am_fb_rpi4_pres_cols): a sink with private arithmetic loses a reference.
# [Amended in place by R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; A5.D10; specs/visible_area.txt 3 T-SPELL,
#  section 4), dated 2026-12-04: A5 replaced this rule. The rectangle is now THREE rungs (WIDE = W-a, node004C's band centred; MID = A3's rectangle,
#  node006F; STD = the standard window), authored once in the same header:
#   (1b) each of AM_FB_RPI4_HB_SCREEN_CCK / HB_END_CCK / HB_START_CCK / LINE_PERIODS / BLANK_END_PERIOD / BLANK_START_PERIOD / PRES_FIRST_PERIOD /
#        PRES_PERIODS / PRES_MARGIN_PERIODS / MID_BORDER_LORES / MID_MARGIN_PERIODS / MID_FIRST_PERIOD / MID_PERIODS is #defined exactly once, in that
#        header; AM_FB_RPI4_PRES_BORDER_LORES (A3's symmetric border) is RETIRED: defined nowhere.
#   (2b) the node004C citation travels with the band's block (HB_*), the node006F citation with the MID rung's (MID_BORDER_LORES).
#   (3b) no source in src/hal/rpi4 (SCOPE3B, pinned by --selftest) spells a band, rung or line number as a bare literal - 186 938 908 784 722 969
#        242 672 666 670 914 913 - outside the AM_FB_RPI4_ definitions and outside the "R0579-PIN" _Static_assert statements (comment-blind,
#        statement-level: the marker is a string, which survives the comment stripping); the hex forms 0x48 0x36 0x0F are banned likewise in the three
#        files this release edits (am_fb_rpi4.h, am_fb_rpi4.c, main.c) - elsewhere in src/hal/rpi4 they are 68000 opcode bytes of the guest images and
#        a nibble mask of the storage driver, not the band (a scope recorded in R0579's gate3_implementation_notes.txt). include/aminds/am_chipset.h's
#        186 (AM_CHIPSET_CUSTOM_CLXDAT, a register offset, frozen by VA-9.1) is outside the scope. R0550's scan of 242 672 913 914 666 over src and
#        include is KEPT for every directory other than src/hal/rpi4.
#   (4b) each of the three sinks (fb_on_line; main.c's efficient_on_line and lut_on_line) names am_fb_rpi4_pres_first, am_fb_rpi4_head_cols and
#        am_fb_rpi4_tail_cols (the spec's list also names pres_cols: the sinks read head_cols / tail_cols, defined THROUGH pres_cols; recorded), and
#        main.c's copy call names am_fb_rpi4_copy_first, _copy_periods and _copy_lines.
#  Was (R0550): (1b) the four PRES_* names incl. PRES_BORDER_LORES; (2b) node006F only; (3b) 242|672|913|914|666 over src and include; (4b)
#  am_fb_rpi4_pres_first and am_fb_rpi4_pres_cols named in am_fb_rpi4.c and main.c.]
FHDR="src/hal/rpi4/am_fb_rpi4.h"
# [Amended by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18 ("a: ratifico (Recommended)"), spec revision 3 10.2 T-PANEL (revision 2's C-9): R0564 keeps
#  a BYTE-PINNED COPY of the shipped driver's header as its test base, releases/R0564_Disk_Menu/tests/host/ref/am_fb_rpi4_base.h - debbe2be's src/hal/rpi4/am_fb_rpi4.h,
#  sha256 below, hashed by T-PANEL at start-up. It is a frozen copy no source includes, not a second spelling, so (1b) leaves it out BY NAME AND ONLY WHILE ITS BYTES
#  ARE THE PIN: an edited copy counts as a definition again and fails here. Was: every hit under src, include and releases counted.]
R0564_REF_H="releases/R0564_Disk_Menu/tests/host/ref/am_fb_rpi4_base.h"
R0564_REF_H_SHA="c68ebafde9559f877765c8a3de33d3d0f013e3d8aedf99e4539589e620d68fc8"
R0564_REF_OK=0
[ -f "${ROOT}/${R0564_REF_H}" ] && [ "$(sha256sum < "${ROOT}/${R0564_REF_H}" | cut -d' ' -f1)" = "${R0564_REF_H_SHA}" ] && R0564_REF_OK=1
for C in AM_FB_RPI4_HB_SCREEN_CCK AM_FB_RPI4_HB_END_CCK AM_FB_RPI4_HB_START_CCK AM_FB_RPI4_LINE_PERIODS AM_FB_RPI4_BLANK_END_PERIOD AM_FB_RPI4_BLANK_START_PERIOD \
         AM_FB_RPI4_PRES_FIRST_PERIOD AM_FB_RPI4_PRES_PERIODS AM_FB_RPI4_PRES_MARGIN_PERIODS \
         AM_FB_RPI4_MID_BORDER_LORES AM_FB_RPI4_MID_MARGIN_PERIODS AM_FB_RPI4_MID_FIRST_PERIOD AM_FB_RPI4_MID_PERIODS ; do
    HITS=$(cd "${ROOT}" && grep -rlE "^[[:space:]]*#[[:space:]]*define[[:space:]]+${C}\b" \
             --include='*.c' --include='*.h' --include='*.S' src include releases 2>/dev/null | sort)
    [ "${R0564_REF_OK}" -eq 1 ] && HITS=$(printf '%s\n' "${HITS}" | grep -vxF "${R0564_REF_H}" || true)
    N=$(printf '%s' "${HITS}" | grep -c . || true)
    if [ "${N}" -ne 1 ] || [ "${HITS}" != "${FHDR}" ]; then
        echo "  [FAIL] (1b) ${C} is defined ${N} time(s) [${HITS}] - it belongs once, in ${FHDR}"
        FAIL=1
    fi
done
HITS=$(cd "${ROOT}" && grep -rlE "^[[:space:]]*#[[:space:]]*define[[:space:]]+AM_FB_RPI4_PRES_BORDER_LORES\b" --include='*.c' --include='*.h' --include='*.S' src include releases 2>/dev/null | sort)
[ "${R0564_REF_OK}" -eq 1 ] && HITS=$(printf '%s\n' "${HITS}" | grep -vxF "${R0564_REF_H}" || true)
if [ -n "${HITS}" ]; then
    echo "  [FAIL] (1b) AM_FB_RPI4_PRES_BORDER_LORES is retired by A5 but defined in [${HITS}]"
    FAIL=1
fi
if ! grep -B4 -A4 'define[[:space:]]\+AM_FB_RPI4_HB_SCREEN_CCK' "${ROOT}/${FHDR}" | grep -q 'node004C'; then
    echo "  [FAIL] (2b) the band's block in ${FHDR} carries no node004C citation (Manifest 6.4)"
    FAIL=1
fi
if ! grep -B4 -A2 'define[[:space:]]\+AM_FB_RPI4_MID_BORDER_LORES' "${ROOT}/${FHDR}" | grep -q 'node006F'; then
    echo "  [FAIL] (2b) the MID rung's block in ${FHDR} carries no node006F citation (Manifest 6.4)"
    FAIL=1
fi
# (3b), R0550's scan kept for every directory other than src/hal/rpi4
BANNED2='242|672|913|914|666'
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    case "${rel}" in src/hal/rpi4/*) continue ;; esac
    OUT=$(gcc -fpreprocessed -dD -E -P -x c "${f}" 2>/dev/null \
          | grep -vE '^[[:space:]]*#[[:space:]]*define[[:space:]]+AM_FB_RPI4_(PRES_|REQ_WIDTH)' \
          | grep -nE "(^|[^0-9A-Za-z_.])(${BANNED2})[uUlL]*([^0-9A-Za-z_]|$)" || true)
    if [ -n "${OUT}" ]; then
        echo "  [FAIL] (3b) ${rel} spells a rectangle number as a literal:"
        printf '         %s\n' ${OUT}
        FAIL=1
    fi
done < <(find "${ROOT}/src" "${ROOT}/include" -name '*.c' -o -name '*.h')
# (3b), R0579's scan of src/hal/rpi4 (statement-level; the R0579-PIN _Static_assert statements exempt)
SCOPE3B="src/hal/rpi4"
SCOPE3B="${DWS_SCOPE3B_OVERRIDE:-${SCOPE3B}}"   # the --selftest's scope mutant only
OUT=$(python3 -I -B - "${ROOT}" ${SCOPE3B} <<'PY'
import os, re, subprocess, sys
root, scopes = sys.argv[1], sys.argv[2:]
DEC = re.compile(r'(^|[^0-9A-Za-z_.])(186|938|908|784|722|969|242|672|666|670|914|913)[uUlL]*([^0-9A-Za-z_]|$)', re.M)
HEX = re.compile(r'(^|[^0-9A-Za-z_.])(0[xX]48|0[xX]36|0[xX]0[fF])[uUlL]*([^0-9A-Za-z_]|$)', re.M)
EDITED = {'src/hal/rpi4/am_fb_rpi4.h', 'src/hal/rpi4/am_fb_rpi4.c', 'src/hal/rpi4/main.c'}
for sc in scopes:
    for dp, _, fs in os.walk(os.path.join(root, sc)):
        for f in sorted(fs):
            if not f.endswith(('.c', '.h')): continue
            rel = os.path.relpath(os.path.join(dp, f), root)
            txt = subprocess.run(['gcc', '-fpreprocessed', '-dD', '-E', '-P', '-x', 'c', os.path.join(dp, f)], capture_output=True, text=True).stdout
            for st in txt.split(';'):
                s2 = '\n'.join(l for l in st.splitlines() if not re.match(r'\s*#\s*define\s+AM_FB_RPI4_', l))
                k = s2.find('_Static_assert')
                if k >= 0 and '"R0579-PIN' in s2[k:]: s2 = s2[:k]
                m = DEC.search(s2) or (HEX.search(s2) if rel in EDITED else None)
                if m: print('%s: %s' % (rel, ' '.join(s2.split())[:160]))
PY
)
if [ -n "${OUT}" ]; then
    echo "  [FAIL] (3b) a band, rung or line number spelled as a literal in ${SCOPE3B}:"
    printf '%s\n' "${OUT}" | sed 's/^/         /'
    FAIL=1
fi
# (4b) each sink names the helpers; the copy call names the three copy helpers
for fn in "src/hal/rpi4/am_fb_rpi4.c:fb_on_line" "src/hal/rpi4/main.c:efficient_on_line" "src/hal/rpi4/main.c:lut_on_line" ; do
    f="${fn%%:*}"; n="${fn#*:}"
    T=$(awk -v n="${n}" 'index($0, "static void " n "(") == 1 {p=1} p {print} p && /^}$/ {exit}' "${ROOT}/${f}")
    for C in am_fb_rpi4_pres_first am_fb_rpi4_head_cols am_fb_rpi4_tail_cols ; do
        if ! printf '%s\n' "${T}" | grep -q "${C}("; then
            echo "  [FAIL] (4b) ${n} (${f}) does not name ${C}"
            FAIL=1
        fi
    done
done
COPYCALL=$(gcc -fpreprocessed -dD -E -P -x c "${ROOT}/src/hal/rpi4/main.c" 2>/dev/null | tr '\n' ' ' | grep -o 'guest_set_present_window([^;]*;' || true)
for C in am_fb_rpi4_copy_first am_fb_rpi4_copy_periods am_fb_rpi4_copy_lines ; do
    if ! printf '%s' "${COPYCALL}" | grep -q "${C}("; then
        echo "  [FAIL] (4b) main.c's guest_set_present_window call does not name ${C}"
        FAIL=1
    fi
done
# (5b) no code outside src/hal/rpi4 names AM_FB_RPI4_PRES_* (specs/presented_area.md 5.2)
if grep -rlE 'AM_FB_RPI4_PRES_' "${ROOT}/src" "${ROOT}/include" 2>/dev/null | grep -v '/src/hal/rpi4/' | grep -q .; then
    echo "  [FAIL] (5b) code outside src/hal/rpi4 names AM_FB_RPI4_PRES_*"
    FAIL=1
fi

# ---------------------------------------------------------------------------------------------------------------------------------------
# R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; A6.D1, A6.D9; specs/full_height.txt
# revision 3, section 3 T-TSPELL; FH-1.1, FH-1.4, FH-9.1), dated 2026-12-06: THE TALL FRAME HAS ONE SPELLING.
#   (1c) each of AM_FB_RPI4_VB_STOP_LINE / FIELD_LINES_LONG / TALL_FIRST_LINE / TALL_LINES / TALL_HEIGHT / TALL_BLACK_LINES / TALL_ROWS and AM_FB_PANEL_TOP_TALL
#        is #defined exactly once, in src/hal/rpi4/am_fb_rpi4.h.
#   (2c) the node0085 citation travels with VB_STOP_LINE's definition, node004D's with FIELD_LINES_LONG's.
#   (3c) no bare 29 284 572 313 150 3432 0x1D in the EDITED files (am_fb_rpi4.h, am_fb_rpi4.c, main.c) outside the AM_FB_ definitions and outside the
#        "R0581-PIN" _Static_assert statements (comment-blind, statement-level, as R0579's (3b)); main.c's three statements that are not the presentation's are
#        EXEMPT BY NAME AND BY TEXT (m-1): "offsetof(am_chipset_t, dsk_dat) == 284u" (the chipset struct's layout assert) and the R-PO bands stage's
#        "2u * 313u * 227u" and "/ 313u" (a bring-up stage's loop guard and band; not the presented frame) - an exempt statement with any OTHER hit fails.
#        29, 150, 284, 313 and 0x1D are NOT scanned directory-wide (usb_cells.h's pt[29] and USB_PT_N 29u, smp_den_k.h's K_HIST_BINS 150u are unrelated).
#   (3d) 572 and 3432 directory-wide (src, include) outside the AM_FB_ definitions and the R0581-PIN asserts.
#   (4c) fb_on_line, efficient_on_line and lut_on_line name am_fb_rpi4_first_line(, am_fb_rpi4_lines( and am_fb_rpi4_tall(; fb_on_line_panel names
#        am_fb_rpi4_first_line(, am_fb_rpi4_lines( and am_fb_rpi4_panel_top(; main.c's copy call names am_fb_rpi4_copy_first_line( and am_fb_rpi4_copy_lines(.
#   (5c) the model's numbers untouched: include/aminds/am_chipset.h still defines AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE 44u and _LINES 256u.
for C in AM_FB_RPI4_VB_STOP_LINE AM_FB_RPI4_FIELD_LINES_LONG AM_FB_RPI4_TALL_FIRST_LINE AM_FB_RPI4_TALL_LINES AM_FB_RPI4_TALL_HEIGHT AM_FB_RPI4_TALL_BLACK_LINES \
         AM_FB_RPI4_TALL_ROWS AM_FB_PANEL_TOP_TALL ; do
    HITS=$(cd "${ROOT}" && grep -rlE "^[[:space:]]*#[[:space:]]*define[[:space:]]+${C}\b" --include='*.c' --include='*.h' --include='*.S' src include releases 2>/dev/null | sort)
    [ "${R0564_REF_OK}" -eq 1 ] && HITS=$(printf '%s\n' "${HITS}" | grep -vxF "${R0564_REF_H}" || true)
    N=$(printf '%s' "${HITS}" | grep -c . || true)
    N1=$(grep -cE "^[[:space:]]*#[[:space:]]*define[[:space:]]+${C}\b" "${ROOT}/${FHDR}" || true)
    if [ "${N}" -ne 1 ] || [ "${HITS}" != "${FHDR}" ] || [ "${N1}" -ne 1 ]; then
        echo "  [FAIL] (1c) ${C} is defined in [${HITS}] (${N1} time(s) in ${FHDR}) - it belongs once, in ${FHDR}"
        FAIL=1
    fi
done
grep -E 'define[[:space:]]+AM_FB_RPI4_VB_STOP_LINE\b' "${ROOT}/${FHDR}" | grep -q 'node0085' || { echo "  [FAIL] (2c) AM_FB_RPI4_VB_STOP_LINE's definition carries no node0085 citation"; FAIL=1; }
grep -E 'define[[:space:]]+AM_FB_RPI4_FIELD_LINES_LONG\b' "${ROOT}/${FHDR}" | grep -q 'node004D' || { echo "  [FAIL] (2c) AM_FB_RPI4_FIELD_LINES_LONG's definition carries no node004D citation"; FAIL=1; }
OUT=$(python3 -I -B - "${ROOT}" <<'PY'
import os, re, subprocess, sys
root = sys.argv[1]
TALL = re.compile(r'(^|[^0-9A-Za-z_.])(29|284|572|313|150|3432|0[xX]1[dD])[uUlL]*([^0-9A-Za-z_]|$)', re.M)
WIDE = re.compile(r'(^|[^0-9A-Za-z_.])(572|3432)[uUlL]*([^0-9A-Za-z_]|$)', re.M)
EDITED = ('src/hal/rpi4/am_fb_rpi4.h', 'src/hal/rpi4/am_fb_rpi4.c', 'src/hal/rpi4/main.c')
EXEMPT = {'src/hal/rpi4/main.c': ('offsetof(am_chipset_t, dsk_dat) == 284u', '2u * 313u * 227u', '((uint32_t)vpos * 8u) / 313u')}
def stmts(path):
    txt = subprocess.run(['gcc', '-fpreprocessed', '-dD', '-E', '-P', '-x', 'c', path], capture_output=True, text=True).stdout
    for st in txt.split(';'):
        s2 = '\n'.join(l for l in st.splitlines() if not re.match(r'\s*#\s*define\s+AM_FB_', l))
        k = s2.find('_Static_assert')
        if k >= 0 and '"R0581-PIN' in s2[k:]: s2 = s2[:k]
        yield s2
files = []
for sc in ('src', 'include'):
    for dp, _, fs in os.walk(os.path.join(root, sc)):
        files += [os.path.relpath(os.path.join(dp, f), root) for f in sorted(fs) if f.endswith(('.c', '.h'))]
for rel in sorted(files):
    rx = TALL if rel in EDITED else WIDE
    for s2 in stmts(os.path.join(root, rel)):
        one = ' '.join(s2.split())
        for ex in EXEMPT.get(rel, ()):
            if ex in one:
                one = one.replace(ex, ' ', 1)
                break
        if rx.search(one): print('%s: %s' % (rel, one[:160]))
PY
)
if [ -n "${OUT}" ]; then
    echo "  [FAIL] (3c/3d) a tall-frame number spelled as a literal:"
    printf '%s\n' "${OUT}" | sed 's/^/         /'
    FAIL=1
fi
for fn in "src/hal/rpi4/am_fb_rpi4.c:fb_on_line:am_fb_rpi4_first_line am_fb_rpi4_lines am_fb_rpi4_tall" \
          "src/hal/rpi4/main.c:efficient_on_line:am_fb_rpi4_first_line am_fb_rpi4_lines am_fb_rpi4_tall" \
          "src/hal/rpi4/main.c:lut_on_line:am_fb_rpi4_first_line am_fb_rpi4_lines am_fb_rpi4_tall" \
          "src/hal/rpi4/am_fb_rpi4.c:fb_on_line_panel:am_fb_rpi4_first_line am_fb_rpi4_lines am_fb_rpi4_panel_top" ; do
    f="${fn%%:*}"; r="${fn#*:}"; n="${r%%:*}"; hs="${r#*:}"
    T=$(awk -v n="${n}" 'index($0, "static void " n "(") == 1 {p=1} p {print} p && /^}$/ {exit}' "${ROOT}/${f}")
    [ -n "${T}" ] || { echo "  [FAIL] (4c) ${n} not found in ${f}"; FAIL=1; continue; }
    for C in ${hs} ; do
        printf '%s\n' "${T}" | grep -q "${C}(" || { echo "  [FAIL] (4c) ${n} (${f}) does not name ${C}"; FAIL=1; }
    done
done
for C in am_fb_rpi4_copy_first_line am_fb_rpi4_copy_lines ; do
    printf '%s' "${COPYCALL}" | grep -q "${C}(" || { echo "  [FAIL] (4c) main.c's guest_set_present_window call does not name ${C}"; FAIL=1; }
done
grep -qE '^#define AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE[[:space:]]+44u' "${ROOT}/${HDR}" && grep -qE '^#define AM_CHIPSET_PAL_STD_WINDOW_LINES[[:space:]]+256u' "${ROOT}/${HDR}" \
    || { echo "  [FAIL] (5c) the model's AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE 44u / _LINES 256u changed in ${HDR}"; FAIL=1; }

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the window is spelled once, in ${HDR}, and every sink names it"
fi

# ---------------------------------------------------------------------------------------------------------------------------------------
# R0579 (specs/visible_area.txt 3 T-SPELL, round 2 m-4), dated 2026-12-04: --selftest. The real tree must pass; each mutant below, applied to a scratch
# copy of src and include (releases read in place through a link), must FAIL: (S1) a bare 186 in a sink; (S2) a pin assert without the marker; (S3) the
# marker in a statement that is not a _Static_assert; (S4) the scope widened beyond src/hal/rpi4 (include/aminds/am_chipset.h's 186 is then caught:
# the scope is pinned); (S5) a sink without head_cols; (S6) the copy call without copy_lines. And the scope variable reads exactly src/hal/rpi4.
if [ "${1:-}" = "--selftest" ] && [ -z "${DWS_ROOT:-}" ]; then
    ST=0
    [ "${FAIL}" -eq 0 ] || { echo "  [FAIL] selftest: the real tree does not pass"; ST=1; }
    [ "$(grep -c '^SCOPE3B="src/hal/rpi4"$' "${SELF}")" = 1 ] && echo "  [PASS] selftest: the (3b) scope is exactly src/hal/rpi4" || { echo "  [FAIL] selftest: the (3b) scope is not pinned to src/hal/rpi4"; ST=1; }
    SX="$(mktemp -d "${TMPDIR:-/tmp}/dws_self.XXXXXX")"
    for M in S1 S2 S3 S4 S5 S6 T1 T2 T3 T4 T5 T6 T7 T8 T9; do   # [R0581: T1-T9 added, T-TSPELL's selftest mutants, one per exemption and per check (spec 3 T-TSPELL)]
        rm -rf "${SX}/t"; mkdir -p "${SX}/t"; cp -r "${ROOT}/src" "${ROOT}/include" "${SX}/t/"; ln -s "${ROOT}/releases" "${SX}/t/releases"
        OVR=""
        python3 -I -B - "${SX}/t" "${M}" <<'PY' || { echo "  [FAIL] selftest ${M}: anchor not found"; ST=1; }
import sys, os
t, m = sys.argv[1], sys.argv[2]
E = {'S1': ('src/hal/rpi4/am_fb_rpi4.c', '    first = am_fb_rpi4_pres_first(fb);\n    head = am_fb_rpi4_head_cols(fb);', '    first = 186u;\n    head = am_fb_rpi4_head_cols(fb);'),
     'S2': ('src/hal/rpi4/am_fb_rpi4.h', '"R0579-PIN: node004C', '"R0579 pin: node004C'),
     'S3': ('src/hal/rpi4/am_fb_rpi4.c', 'static unsigned g_req_rung;', 'static unsigned g_req_rung; static const unsigned r0579_self = 938u + sizeof("R0579-PIN");'),
     'S4': None,
     'S5': ('src/hal/rpi4/main.c', '    head = am_fb_rpi4_head_cols(fb);\n', '    head = am_fb_rpi4_pres_cols(fb) - 62u;\n'),
     'S6': ('src/hal/rpi4/main.c', 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb),', 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), AM_CHIPSET_PAL_STD_WINDOW_LINES,'),   # [R0581: the anchor re-pointed - A6 changed the call's first argument (FH-4.1); the mutant is the same]
     'T1': ('src/hal/rpi4/am_fb_rpi4.c', '    fl = am_fb_rpi4_first_line(fb);\n    nl = am_fb_rpi4_lines(fb);\n    tall = am_fb_rpi4_tall(fb);', '    fl = am_fb_rpi4_tall(fb) ? 29u : 44u;\n    nl = am_fb_rpi4_lines(fb);\n    tall = am_fb_rpi4_tall(fb);'),
     'T2': ('src/hal/rpi4/am_fb_rpi4.h', '"R0581-PIN: node0085', '"R0581 pin: node0085'),
     'T3': ('src/hal/rpi4/am_fb_rpi4.c', 'static unsigned g_req_rung;', 'static unsigned g_req_rung; static const unsigned r0581_self = 572u + sizeof("R0581-PIN");'),
     'T4': ('src/hal/rpi4/main.c', '    guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb),', '    (void)(284u + offsetof(am_chipset_t, dsk_dat)); guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb),'),
     'T5': ('src/hal/rpi4/main.c', '        _Static_assert(AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES <= AM_FB_RPI4_FIELD_LINES_LONG,', '        _Static_assert(AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES <= 313u,'),
     'T6': ('src/hal/rpi4/main.c', '    fl = am_fb_rpi4_first_line(fb);\n', '    fl = am_fb_rpi4_copy_first_line(fb);\n'),
     'T7': ('src/hal/rpi4/main.c', 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb),', 'guest_set_present_window(am_fb_rpi4_first_line(&g_fb),'),
     'T8': ('src/machine/am_bus.c', 'am_status_t am_bus_present_window(am_bus_t *bus, unsigned first_line, unsigned lines,', 'static const unsigned r0581_rows = 3432u;\nam_status_t am_bus_present_window(am_bus_t *bus, unsigned first_line, unsigned lines,'),
     'T9': ('include/aminds/am_chipset.h', '#define AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE    44u', '#define AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE    29u')}
e = E[m]
if e is None: sys.exit(0)
p = os.path.join(t, e[0]); s = open(p, encoding='utf-8').read()
n = s.count(e[1])
if n < 1: sys.exit('anchor %r found %d times' % (e[1], n))
open(p, 'w', encoding='utf-8').write(s.replace(e[1], e[2], 1))
PY
        [ "${M}" = S4 ] && OVR="src/hal/rpi4 include"
        if DWS_ROOT="${SX}/t" DWS_SCOPE3B_OVERRIDE="${OVR}" bash "${SELF}" > "${SX}/out.txt" 2>&1; then
            echo "  [FAIL] selftest ${M}: the mutant PASSES the check"; ST=1
        else
            echo "  [PASS] selftest ${M}: the mutant fails the check ($(grep -m1 '\[FAIL\]' "${SX}/out.txt" | sed 's/^ *//' | cut -c1-110))"
        fi
    done
    rm -rf "${SX}"
    [ "${ST}" -eq 0 ] && echo "  [PASS] --selftest: the real tree passes, every mutant fails" || echo "  [FAIL] --selftest"
    exit "${ST}"
fi
exit "${FAIL}"
