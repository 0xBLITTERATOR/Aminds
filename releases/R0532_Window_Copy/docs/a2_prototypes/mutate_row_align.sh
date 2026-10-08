#!/usr/bin/env bash
# R0532 A2 rev 2 (Gate 2 condition C4): THE R-ROW-ALIGN ASSERTS, PROVED BY MUTATION (host compile only; the image-level kill is the tier check).
# PROTOTYPE: moves to releases/R0532_Window_Copy/tests/host/ at Gate 3.
#   0   the tree as given (D1 applied) compiles a TU that includes the three headers.
#   A-1 _Alignas(16) removed from den_line..den_spr (Denise's line buffers)       -> a static assert fires
#   A-1b _Alignas(16) removed from am_den_row_t's three arrays                      -> a static assert fires
#   A-1c _Alignas(16) removed from am_den_row_t.colour ALONE                        -> an EQUIVALENT mutant (declared): colour is at offset 16 of a type the
#        other two arrays keep 16-aligned, so no byte moves; the offsetof assert would catch a later edit that moves it
#   A-2 _Alignas(16) removed from am_pres_row_t.colour                             -> a static assert fires
#   A-3d _Alignas(8) in place of _Alignas(16) on Denise's six members only         -> the offsetof asserts do NOT fire (544, 4,192, 6,016, 16, 1,840 and
#        2,752 are multiples of 16 by coincidence of the member sizes: the review's finding C4, reproduced); the size and _Alignof asserts kill it
#   A-3  _Alignas(8) on all seven                                                   -> killed (the log row's colour lands at 24, not a multiple of 16)
# usage: mutate_row_align.sh <tree-with-D1>
set -u
T0="$(cd "${1:?tree}" && pwd)"; W="$(mktemp -d "${TMPDIR:-/tmp}/r0532_ra.XXXXXX")"; trap 'rm -rf "$W"' EXIT
BAD=0
printf '#include "aminds/am_machine.h"\n#include "aminds/am_denise.h"\n#include "aminds/am_present.h"\nint main(void){return 0;}\n' > "$W/tu.c"
build() { rm -rf "$W/inc"; mkdir -p "$W/inc"; cp -r "$T0/include/aminds" "$W/inc/aminds"; }
try() { gcc -std=gnu11 -fsyntax-only -I"$W/inc" "$W/tu.c" 2>&1 | grep -E "static assertion failed" | sed -E 's/.*static assertion failed: //' | sort -u; }
build; r=$(try); if [ -z "$r" ]; then echo "0   unmutated: compiles, no assert fires: ok"; else echo "0   *** the unmutated tree fires: $r"; BAD=1; fi
mut() { # mut <label> <sed-expr-on-denise> <sed-expr-on-present>
    build
    [ -n "$2" ] && sed -E -i "$2" "$W/inc/aminds/am_denise.h"
    [ -n "$3" ] && sed -E -i "$3" "$W/inc/aminds/am_present.h"
    echo "$1"; r=$(try); if [ -z "$r" ]; then echo "    *** SURVIVED: no assert fired"; BAD=1; else echo "$r" | sed 's/^/    fires: /'; fi
}
mut "A-1  den_line/den_code/den_spr lose _Alignas" 's/_Alignas\(16\) (uint16_t den_line|uint8_t  den_code|uint8_t  den_spr)/\1/' ""
mut "A-1b am_den_row_t's three arrays lose _Alignas" 's/_Alignas\(16\) (uint16_t colour|uint8_t  code|uint8_t  spr)/\1/' ""
build; sed -E -i 's/_Alignas\(16\) (uint16_t colour)/\1/' "$W/inc/aminds/am_denise.h"
echo "A-1c am_den_row_t.colour alone loses _Alignas (an EQUIVALENT mutant: colour sits at offset 16 of a struct the other two arrays keep 16-aligned; no byte moves)"
r=$(try); [ -z "$r" ] && echo "    declared equivalent: nothing fires, nothing changes" || { echo "$r" | sed 's/^/    fires: /'; }
mut "A-2  am_pres_row_t.colour loses _Alignas" "" 's/_Alignas\(16\) (uint16_t colour)/\1/'
# A-3: _Alignas(8) for _Alignas(16). Two forms: on all seven members, and on Denise's six only (the case in which the offsetof asserts alone pass).
echo "A-3d _Alignas(8) on Denise's six members only"
build; sed -E -i 's/_Alignas\(16\)/_Alignas(8)/' "$W/inc/aminds/am_denise.h"
r=$(try)
if [ -z "$r" ]; then echo "    *** SURVIVED"; BAD=1; else echo "$r" | sed 's/^/    fires: /'
   if echo "$r" | grep -qE "arrays must stay 16-byte aligned|line buffers must stay 16-byte aligned"; then echo "    *** an offsetof assert fired: the coincidence the review described (544, 4,192, 6,016, 16, 1,840, 2,752 are multiples of 16) did not hold"; BAD=1
   else echo "    the offsetof asserts did NOT fire (the review's coincidence reproduced); killed by the size / _Alignof asserts alone"; fi
   echo "$r" | grep -q "own alignment" || { echo "    *** the _Alignof assert did not fire"; BAD=1; }; fi
echo "A-3  _Alignas(8) on all seven"
build; sed -E -i 's/_Alignas\(16\)/_Alignas(8)/' "$W/inc/aminds/am_denise.h" "$W/inc/aminds/am_present.h"
r=$(try); if [ -z "$r" ]; then echo "    *** SURVIVED"; BAD=1; else echo "$r" | sed 's/^/    fires: /'; fi
[ "$BAD" -eq 0 ] && echo "ALL AS EXPECTED" || echo "*** SOMETHING IS WRONG"
exit $BAD
