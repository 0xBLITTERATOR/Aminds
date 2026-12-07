#!/usr/bin/env bash
#
# recut_declared_r0582.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md revision 3,
# CC-15.12 row 10; a copy of R0581's recut_declared_r0581.sh, which it does not edit). Model in force: Opus 5.5.
# Re-cuts R0582's DECLARED PATCHES - the frozen-view layer, tests/r0542_frozen_view.py's R0582_DECLARED, the TWENTY-FOURTH layer, the first to come off - of the THREE files
# R0582 edits that a frozen-view check reads through pre_r0542 or the R0567 / R0568 structure checks, none of whose edits is under an option: src/hal/rpi4/am_fb_rpi4.c (the
# publication's clean removed, its dsb sy, am_fb_rpi4_clean_stride), src/hal/rpi4/am_fb_rpi4.h (the publication's doc, the stride's declaration) and src/hal/rpi4/main.c (fc_start's
# clean-range filling and boot line, fc_status's fcl / fcmax, fc_field's WARNING flip-span), against the base B = 7bd62868 (R0581's head, the branch R0582 is built on),
# "git diff --abbrev=7 against B's text", writes them to releases/R0582_Clean_Core2/tests/host/declared/<rel with / as __>.patch and prints the sha256 each pin reads.
# smp_flip_cells.h, smp_flip_worker_main.c and core0_probe.h are R0582's too, but no frozen-view reader fails on them (settled by running every reader without the layer:
# docs/gate3/gate3_implementation_notes.txt), so they have no patch.
# It must be RE-CUT in any commit that edits one of the three files (the R0572-R0581 rule). With --pin it also rewrites the three pins in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0582.sh [--pin] [<base commit, default 7bd62868>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-7bd62868}"
mkdir -p "${HERE}/declared"
for REL in src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/am_fb_rpi4.h src/hal/rpi4/main.c; do
    P="${HERE}/declared/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0582 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0582_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0582_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
