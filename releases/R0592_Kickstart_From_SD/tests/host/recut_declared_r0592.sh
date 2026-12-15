#!/usr/bin/env bash
#
# recut_declared_r0592.sh - R0592 Gate 3 (ADR-0097 D6 / KS-5A, RATIFIED by Francesco 2026-12-15, "a: ratifico (Recommended)"; R0589's recut_declared_r0589.sh, read, not edited).
# Re-cuts R0592's DECLARED PATCHES for THE FROZEN VIEW (tests/r0542_frozen_view.py's R0592_DECLARED, the TWENTY-NINTH layer, the first to come off): the nine files R0592 edits
# (eight under src/hal/rpi4/, and tests/check_smp_release.sh, read by B12 and F3 as the base's text) - CMakeLists.txt (the embedding mechanism replaced by the boolean option, the nine messages), main.c (the card stop, the ROM step, the stop screen's call),
# guest.c and guest.h (the ROM handed in, no embedded array), am_fb_rpi4.c and am_fb_rpi4.h (the stop screen), am_storage_rpi4.c and am_storage_rpi4.h (the one whole-file read).
# Each is "git diff --abbrev=7 against the base B" (dd7689d3, main at R0592's branch point). No src/machine file is edited, so there is no OFF preprocessed-identity hunk.
# Writes releases/R0592_Kickstart_From_SD/tests/host/declared/<rel with / as __>.patch and prints each sha256; it must be RE-CUT in any commit that edits one of the files (and B
# moves to the merged main when main is merged in). With --pin it also rewrites the pins in tests/r0542_frozen_view.py (idempotent: the same tree gives the same patches and pins).
# Usage: bash recut_declared_r0592.sh [--pin] [<base commit, default dd7689d3>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-dd7689d3}"
D="${HERE}/declared"
mkdir -p "${D}"
for REL in src/hal/rpi4/CMakeLists.txt src/hal/rpi4/main.c src/hal/rpi4/guest.c src/hal/rpi4/guest.h src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/am_fb_rpi4.h src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_storage_rpi4.h tests/check_smp_release.sh; do
    P="${D}/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0592 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0592_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0592_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
