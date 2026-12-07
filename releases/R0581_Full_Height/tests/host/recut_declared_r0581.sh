#!/usr/bin/env bash
#
# recut_declared_r0581.sh - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; specs/full_height.txt revision 3;
# a copy of R0579's recut_declared_r0579.sh, which it does not edit). Model in force: Opus 5.5.
# Re-cuts R0581's DECLARED PATCHES - the frozen-view layer, tests/r0542_frozen_view.py's R0581_DECLARED, the TWENTY-THIRD layer, the first to come off - of the FOUR files R0581 edits
# and none of whose edits is under an option: src/hal/rpi4/am_fb_rpi4.c (the tall frame's sinks, the black at vpos 311, the ladder's rung 3, the boot line, the clean range),
# src/hal/rpi4/am_fb_rpi4.h (A6's constants and helpers), src/hal/rpi4/main.c (efficient_on_line / lut_on_line, the copy range, the comments) and src/hal/rpi4/config.txt (the header
# sentence and max_framebuffer_height=1500, FH-7.1; read by tests/check_smp_barrier.sh B12 through pre_r0542, before R0554's declared hunk), against the base B = f6cf921e (the
# ratified commit, main), "git diff --abbrev=7 against B's text", writes them to releases/R0581_Full_Height/tests/host/declared/<rel with / as __>.patch and prints the sha256 each
# pin reads. flip_cal.c (annotation only, FH-10.1) is read by no frozen-view check and has no patch.
# FOUND BY: R0581 Gate 3's development pass over the verify recipe (R0567 check_usbp_structure.sh (a), R0568 check_usbh_structure.sh (a), tests/check_smp_barrier.sh B11 and B12); the
# spec's section 4 did not list this layer - R0575's and R0579's precedent, recorded as a finding in gate3_record.txt.
# It must be RE-CUT in any commit that edits one of the four files (the R0572-R0579 rule). With --pin it also rewrites the four pins in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0581.sh [--pin] [<base commit, default f6cf921e>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-f6cf921e}"
mkdir -p "${HERE}/declared"
for REL in src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/am_fb_rpi4.h src/hal/rpi4/main.c src/hal/rpi4/config.txt; do
    P="${HERE}/declared/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0581 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0581_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0581_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
