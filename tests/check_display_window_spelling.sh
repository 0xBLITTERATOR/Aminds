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
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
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
for f in src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/main.c ; do
    for C in FIRST_PERIOD PERIODS FIRST_LINE LINES ; do
        if ! grep -q "AM_CHIPSET_PAL_STD_WINDOW_${C}" "${ROOT}/${f}"; then
            echo "  [FAIL] ${f} does not name AM_CHIPSET_PAL_STD_WINDOW_${C}"
            FAIL=1
        fi
    done
done
# main.c holds TWO replica sinks beside the shipped one (R0461's N-1
# finding: a replica with a different crop presents a different
# rectangle). Both must carry the crop.
NCROP=$(grep -c "AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE" "${ROOT}/src/hal/rpi4/main.c" || true)
if [ "${NCROP}" -lt 4 ]; then
    echo "  [FAIL] main.c's two replica sinks do not both crop (${NCROP} references to FIRST_LINE, expected >= 4)"
    FAIL=1
fi

# ---------------------------------------------------------------------------------------------------------------------------------------
# R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"; A3.D10; specs/presented_area.md 3, 5.1):
# THE PRESENTED RECTANGLE HAS ONE SPELLING TOO. The four AM_CHIPSET_PAL_STD_WINDOW_* above stay the model's (checks 1-4 are kept as written);
# the rectangle (the standard window plus node006F's eight lores pixels each side) is the platform's, authored once in src/hal/rpi4/am_fb_rpi4.h.
#   (1b) each of AM_FB_RPI4_PRES_BORDER_LORES / _MARGIN_PERIODS / _FIRST_PERIOD / _PERIODS is #defined exactly once, in that header.
#   (2b) the node006F citation travels with the block.
#   (3b) no source spells a rectangle number as a bare literal (comment-blind; the new definitions are not literals).
#   (4b) the shipped sink and main.c name the helpers (am_fb_rpi4_pres_first, am_fb_rpi4_pres_cols): a sink with private arithmetic loses a reference.
FHDR="src/hal/rpi4/am_fb_rpi4.h"
# [Amended by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18 ("a: ratifico (Recommended)"), spec revision 3 10.2 T-PANEL (revision 2's C-9): R0564 keeps
#  a BYTE-PINNED COPY of the shipped driver's header as its test base, releases/R0564_Disk_Menu/tests/host/ref/am_fb_rpi4_base.h - debbe2be's src/hal/rpi4/am_fb_rpi4.h,
#  sha256 below, hashed by T-PANEL at start-up. It is a frozen copy no source includes, not a second spelling, so (1b) leaves it out BY NAME AND ONLY WHILE ITS BYTES
#  ARE THE PIN: an edited copy counts as a definition again and fails here. Was: every hit under src, include and releases counted.]
R0564_REF_H="releases/R0564_Disk_Menu/tests/host/ref/am_fb_rpi4_base.h"
R0564_REF_H_SHA="c68ebafde9559f877765c8a3de33d3d0f013e3d8aedf99e4539589e620d68fc8"
R0564_REF_OK=0
[ -f "${ROOT}/${R0564_REF_H}" ] && [ "$(sha256sum < "${ROOT}/${R0564_REF_H}" | cut -d' ' -f1)" = "${R0564_REF_H_SHA}" ] && R0564_REF_OK=1
for C in AM_FB_RPI4_PRES_BORDER_LORES AM_FB_RPI4_PRES_MARGIN_PERIODS AM_FB_RPI4_PRES_FIRST_PERIOD AM_FB_RPI4_PRES_PERIODS ; do
    HITS=$(cd "${ROOT}" && grep -rlE "^[[:space:]]*#[[:space:]]*define[[:space:]]+${C}\b" \
             --include='*.c' --include='*.h' --include='*.S' src include releases 2>/dev/null | sort)
    [ "${R0564_REF_OK}" -eq 1 ] && HITS=$(printf '%s\n' "${HITS}" | grep -vxF "${R0564_REF_H}" || true)
    N=$(printf '%s' "${HITS}" | grep -c . || true)
    if [ "${N}" -ne 1 ] || [ "${HITS}" != "${FHDR}" ]; then
        echo "  [FAIL] (1b) ${C} is defined ${N} time(s) [${HITS}] - it belongs once, in ${FHDR}"
        FAIL=1
    fi
done
if ! grep -B2 -A2 'define[[:space:]]\+AM_FB_RPI4_PRES_BORDER_LORES' "${ROOT}/${FHDR}" | grep -q 'node006F' \
   || ! grep -q 'node006F' "${ROOT}/${FHDR}"; then
    echo "  [FAIL] (2b) the rectangle's block in ${FHDR} carries no node006F citation (Manifest 6.4)"
    FAIL=1
fi
BANNED2='242|672|913|914|666'
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    OUT=$(gcc -fpreprocessed -dD -E -P -x c "${f}" 2>/dev/null \
          | grep -vE '^[[:space:]]*#[[:space:]]*define[[:space:]]+AM_FB_RPI4_(PRES_|REQ_WIDTH)' \
          | grep -nE "(^|[^0-9A-Za-z_.])(${BANNED2})[uUlL]*([^0-9A-Za-z_]|$)" || true)
    if [ -n "${OUT}" ]; then
        echo "  [FAIL] (3b) ${rel} spells a rectangle number as a literal:"
        printf '         %s\n' ${OUT}
        FAIL=1
    fi
done < <(find "${ROOT}/src" "${ROOT}/include" -name '*.c' -o -name '*.h')
for f in src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/main.c ; do
    for C in am_fb_rpi4_pres_first am_fb_rpi4_pres_cols ; do
        if ! grep -q "${C}" "${ROOT}/${f}"; then
            echo "  [FAIL] (4b) ${f} does not name ${C}"
            FAIL=1
        fi
    done
done
# (5b) no code outside src/hal/rpi4 names AM_FB_RPI4_PRES_* (specs/presented_area.md 5.2)
if grep -rlE 'AM_FB_RPI4_PRES_' "${ROOT}/src" "${ROOT}/include" 2>/dev/null | grep -v '/src/hal/rpi4/' | grep -q .; then
    echo "  [FAIL] (5b) code outside src/hal/rpi4 names AM_FB_RPI4_PRES_*"
    FAIL=1
fi

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the window is spelled once, in ${HDR}, and every sink names it"
fi
exit "${FAIL}"
