#!/usr/bin/env bash
#
# recut_declared_r0579.sh - R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt 4, VA-10.6; a copy of R0577's
# recut_declared_r0577.sh, which it does not edit): re-cuts R0579's DECLARED PATCHES - the frozen-view layer, tests/r0542_frozen_view.py's R0579_DECLARED, the TWENTY-FIRST layer, the
# first to come off - of the THREE files R0579 edits in code and none of whose edits is under an option: src/hal/rpi4/am_fb_rpi4.c (the composed row, the ladder, the boot line),
# src/hal/rpi4/am_fb_rpi4.h (the A5 constants and helpers) and src/hal/rpi4/main.c (efficient_on_line / lut_on_line's tail and head, the copy range, the comments), against the base
# B = d8301e3e (R0579 Gate 3's base: main after R0577's freeze plus R0579's Gate 0-2 documents), "git diff --abbrev=7 against B's text", writes them to
# releases/R0579_Visible_Area/tests/host/declared/<rel with / as __>.patch and prints the sha256 each pin reads. flip_cal.c (one comment line, VA-10.6 "annotation only") is not
# read by any frozen-view check and has no patch. It must be RE-CUT in any commit that edits one of the three files (the R0572-R0577 rule) and, after R0578's integration, against
# the new base (gate3_record.txt). With --pin it also rewrites the three pins in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0579.sh [--pin] [<base commit, default d8301e3e>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-d8301e3e}"
mkdir -p "${HERE}/declared"
for REL in src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/am_fb_rpi4.h src/hal/rpi4/main.c; do
    P="${HERE}/declared/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0579 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0579_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0579_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
