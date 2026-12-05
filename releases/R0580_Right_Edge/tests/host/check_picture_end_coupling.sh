#!/usr/bin/env bash
#
# check_picture_end_coupling.sh - R0580 T-COUPLE (specs/right_edge.txt 7.7 and 1.5 (c); ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico
# (Recommended)"; register row R-DIW-PICEND-COUPLING). Written at Gate 3 after the merge of main holding R0579 (1.5 (c): "its absence on a main that
# holds R0579 is a Gate 3 stop"). Model in force: Opus 5.5.
#
# THE COUPLING IS A CHECK, NOT AN INCLUDE (Manifest 14.3: the machine cannot include a HAL constant). Both numbers are DERIVED FROM THEIR DEFINITIONS
# by compiling them, never re-spelled here:
#   BLANK = AM_FB_RPI4_BLANK_START_PERIOD (src/hal/rpi4/am_fb_rpi4.h, R0579 VA-1.1: node004C's three numbers; 938)
#   LINE  = AM_FB_RPI4_LINE_PERIODS       (the same header: the row's periods; 908)
#   B     = AM_DEN_PICTURE_END_P          (include/aminds/am_denise.h, the machine; reference/include/aminds/am_chipset.h, the Frozen Reference)
# and it requires:
#   (1) BLANK - LINE is EVEN (the lores constant cannot represent an odd period: an odd value FAILS rather than truncating, 1.5 (c) revision 3);
#   (2) (BLANK - LINE) / 2 == B in the machine;
#   (3) the Reference's B equals the machine's (one value, two spellings: T-SPELL's "defined once per tree").
# --selftest (RM38, "the constants one apart"): the check is run on SCRATCH COPIES of the three headers with (a) the machine's B moved to B + 1, (b) the
# Reference's B moved to B + 1, (c) the machine's B moved to B - 1; each must FAIL. The repository's files are never edited.
# Usage: bash check_picture_end_coupling.sh [--root DIR] | --selftest        exit 0 iff the coupling holds (selftest: iff every mutant fails)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "${HERE}/../../../.." && pwd)"
CC="${CC:-gcc}"

check() {   # check <root>  -> prints the figures and the verdicts; exit 0 iff (1)-(3) hold
    local R="$1" T rc=0 m r
    T="$(mktemp -d "${TMPDIR:-/tmp}/r0580_couple.XXXXXX")"
    cat > "${T}/m.c" <<'EOF'
#include <stdio.h>
#include "aminds/am_denise.h"
#include "am_fb_rpi4.h"
int main(void) { printf("%u %u %u\n", (unsigned)AM_FB_RPI4_BLANK_START_PERIOD, (unsigned)AM_FB_RPI4_LINE_PERIODS, (unsigned)AM_DEN_PICTURE_END_P); return 0; }
EOF
    cat > "${T}/r.c" <<'EOF'
#include <stdio.h>
#include "aminds/am_chipset.h"
int main(void) { printf("%u\n", (unsigned)AM_DEN_PICTURE_END_P); return 0; }
EOF
    if ! "${CC}" -std=c17 -Wall -Wextra -Werror -I "${R}/include" -I "${R}/src/hal/rpi4" "${T}/m.c" -o "${T}/m" 2> "${T}/m.err"; then
        echo "  [FAIL] *** T-COUPLE the machine and HAL headers do not compile together:"; sed 's/^/    /' "${T}/m.err" | head -5; rm -rf "${T}"; return 1
    fi
    if ! "${CC}" -std=c17 -Wall -Wextra -Werror -I "${R}/reference/include" "${T}/r.c" -o "${T}/r" 2> "${T}/r.err"; then
        echo "  [FAIL] *** T-COUPLE the Reference's header does not compile:"; sed 's/^/    /' "${T}/r.err" | head -5; rm -rf "${T}"; return 1
    fi
    read -r BLANK LINE B < <("${T}/m"); RB="$("${T}/r")"; rm -rf "${T}"
    echo "  BLANK_START_PERIOD ${BLANK}, LINE_PERIODS ${LINE}, AM_DEN_PICTURE_END_P ${B} (machine), ${RB} (Reference)"
    m=$(( BLANK - LINE ))
    if [ "${m}" -ge 0 ] && [ $(( m % 2 )) -eq 0 ]; then echo "  [PASS] (1) BLANK - LINE = ${m} is even and not negative"; else echo "  [FAIL] *** T-COUPLE (1) BLANK - LINE = ${m} is odd or negative: the lores constant cannot represent it"; rc=1; fi
    r=$(( m / 2 ))
    if [ "${r}" -eq "${B}" ]; then echo "  [PASS] (2) (BLANK - LINE) / 2 = ${r} = AM_DEN_PICTURE_END_P (machine)"; else echo "  [FAIL] *** T-COUPLE (2) (BLANK - LINE) / 2 = ${r}, AM_DEN_PICTURE_END_P (machine) = ${B}: the picture's end and the blanking start disagree"; rc=1; fi
    if [ "${RB}" -eq "${B}" ]; then echo "  [PASS] (3) the Reference's AM_DEN_PICTURE_END_P = ${RB} = the machine's"; else echo "  [FAIL] *** T-COUPLE (3) the Reference's AM_DEN_PICTURE_END_P = ${RB}, the machine's = ${B}"; rc=1; fi
    return ${rc}
}

if [ "${1:-}" = "--selftest" ]; then
    echo "=== R0580 T-COUPLE --selftest (RM38: the constants one apart) ==="
    ok=1
    for mut in machine_plus reference_plus machine_minus; do
        S="$(mktemp -d "${TMPDIR:-/tmp}/r0580_couple_st.XXXXXX")"
        mkdir -p "${S}/include" "${S}/src/hal/rpi4" "${S}/reference"
        cp -r "${REPO}/include/." "${S}/include/"; cp -r "${REPO}/reference/include" "${S}/reference/"; cp "${REPO}/src/hal/rpi4/"*.h "${S}/src/hal/rpi4/"
        python3 -I - "${S}" "${mut}" <<'EOF' || { echo "  [FAIL] the mutant text does not apply exactly once"; exit 2; }
import sys, re
S, mut = sys.argv[1], sys.argv[2]
f = S + ('/reference/include/aminds/am_chipset.h' if mut.startswith('reference') else '/include/aminds/am_denise.h')
s = open(f).read()
m = re.findall(r'#define AM_DEN_PICTURE_END_P (\d+)u\n', s)
assert len(m) == 1, m
v = int(m[0]) + (1 if mut.endswith('plus') else -1)
s = s.replace('#define AM_DEN_PICTURE_END_P %su\n' % m[0], '#define AM_DEN_PICTURE_END_P %du\n' % v)
open(f, 'w').write(s)
EOF
        if out="$(check "${S}")"; then echo "  [FAIL] RM38 ${mut}: SURVIVED (the check passed)"; ok=0; else echo "  [PASS] RM38 ${mut}: KILLED ($(echo "${out}" | grep -m1 'FAIL' | sed 's/^ *//' | cut -c1-120))"; fi
        rm -rf "${S}"
    done
    echo "R0580 T-COUPLE selftest: $([ ${ok} = 1 ] && echo 'every mutant killed' || echo 'A MUTANT SURVIVED')"
    [ ${ok} = 1 ]; exit $?
fi
ROOT="${REPO}"; [ "${1:-}" = "--root" ] && ROOT="${2:?root}"
echo "=== R0580 T-COUPLE: the picture's end against R0579's blanking start (root ${ROOT}) ==="
if check "${ROOT}"; then echo "R0580 T-COUPLE: PASS"; exit 0; else echo "R0580 T-COUPLE: FAIL"; exit 1; fi
