#!/usr/bin/env bash
#
# recut_declared_r0587.sh - R0587 Gate 3 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13, "a: emendamento di ADR-0049 (Recommended)", "a: ratifico (Recommended)"; specs/spec.md AB-3.1;
# the pattern of R0581's recut_declared_r0581.sh, which it does not edit). Model in force: Sonnet 5.5.
# Re-cuts R0587's DECLARED PATCH - the frozen-view layer, tests/r0542_frozen_view.py's R0587_DECLARED, the TWENTY-SIXTH layer, the first to come off - of the ONE file R0587 edits:
# src/hal/rpi4/config.txt (the header sentence and arm_boost=1 with its comment), against the base B = fed1f654 (main, the commit R0587 branched from), "git diff --abbrev=7 against B's text",
# writes it to releases/R0587_ARM_Boost/tests/host/declared/<rel with / as __>.patch and prints the sha256 the pin reads. It must be RE-CUT in any commit that edits config.txt again.
# With --pin it also rewrites the pin in tests/r0542_frozen_view.py and in check_config_r0581.sh (step 0 pins the same patch).
# Usage: bash recut_declared_r0587.sh [--pin] [<base commit, default fed1f654>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-fed1f654}"
mkdir -p "${HERE}/declared"
REL=src/hal/rpi4/config.txt
P="${HERE}/declared/${REL//\//__}.patch"
git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
[ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0587 edit against ${B})"; exit 1; }
S="$(sha256sum "${P}" | cut -d' ' -f1)"
echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
if [ "${PIN}" = 1 ]; then
    python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${S}" <<'PY'
import re, sys
p, s = sys.argv[1], sys.argv[2]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0587_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/config.txt":\s*")[0-9a-f]{64}(")', r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0587_DECLARED's pin is not in %s" % p)
open(p, "w", encoding="utf-8").write(n[0]); print("pin written in r0542_frozen_view.py")
PY
    python3 -I -B - "${HERE}/../../../R0581_Full_Height/tests/host/check_config_r0581.sh" "${S}" <<'PY'
import re, sys
p, s = sys.argv[1], sys.argv[2]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0587_PATCH_SHA256=")[0-9a-f]{64}(")', r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0587_PATCH_SHA256 is not in %s" % p)
open(p, "w", encoding="utf-8").write(n[0]); print("pin written in check_config_r0581.sh")
PY
fi
