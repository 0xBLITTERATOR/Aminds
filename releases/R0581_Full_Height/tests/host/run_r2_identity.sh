#!/usr/bin/env bash
# run_r2_identity.sh - R0581 Gate 3 ROUND 2 (his "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)": the lightening of core 0's draw, every pixel
# identical; docs/gate3/round2_design.txt section 6, T-R2-ID). Model in force: Opus 5.5.
# Builds test_r2_identity.c four times - against ROUND 1's driver (r2/am_fb_rpi4_round1.c.txt, byte for byte dc27e438's src/hal/rpi4/am_fb_rpi4.c, sha256
# pinned below) and against the tree's driver (R0581_SRC / R0581_INC for a mutant's copy), each std and flip with the cut (the shipped pair) - through
# common_fh.sh's scratch copy and substitutions, plus THE ROUND-2 SEAM on the tree's driver: each helper's quad return ("    return n & ~3u;", required
# exactly twice) also counts into am_test_quads. Requires: the two builds of each variant print the same digest lines (every field of every scenario); the
# round-2 build reports quads > 0 and passes its own R2_EXPECT checks (the quad path taken exactly where every written row is 16-aligned); round 1's copy
# carries no seam site. Usage: bash run_r2_identity.sh     exit 0 iff all hold
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
R1="${HERE}/r2/am_fb_rpi4_round1.c.txt"
R1_SHA="dcde7a07f21b5bceea7a02aa2b6f71fc47ceec5a316de8409a200e1fa9869409"
rc=0
[ "$(sha256sum "${R1}" | cut -d' ' -f1)" = "${R1_SHA}" ] && echo "  [PASS] round 1's driver copy: sha256 ${R1_SHA:0:16}... (dc27e438's am_fb_rpi4.c)" || { echo "  [FAIL] round 1's driver copy has another sha256"; exit 1; }
mkdir -p "${X}/r1src"; cp "${R1}" "${X}/r1src/am_fb_rpi4.c"; cp "${SRC}/am_fb_rpi4.h" "${X}/r1src/am_fb_rpi4.h"
[ "$(grep -c -F '    return n & ~3u;' "${X}/r1src/am_fb_rpi4.c")" = 0 ] || { echo "  [FAIL] round 1's copy carries a quad return"; exit 1; }
TREE_SRC="${SRC}"
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    for side in r1 r2; do
        d="${X}/${name}-${side}"
        if [ "${side}" = r1 ]; then SRC="${X}/r1src"; else SRC="${TREE_SRC}"; fi
        build_driver "${d}"
        SRC="${TREE_SRC}"
        exp=""
        if [ "${side}" = r2 ]; then
            n="$(grep -c -F '    return n & ~3u;' "${d}/am_fb_rpi4.c")"
            [ "${n}" = 2 ] || { echo "  [FAIL] ${name}: the round-2 seam (the helpers' quad return) applies ${n} times, not 2"; rc=1; continue; }
            sed -i 's/^    return n \& ~3u;$/    { extern unsigned long am_test_quads; am_test_quads++; } return n \& ~3u;/' "${d}/am_fb_rpi4.c"
            exp="-DR2_EXPECT"
        fi
        gcc ${CFLAGS_COMMON} ${def} ${exp} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_r2_identity.c" "${d}/am_fb_rpi4.c" 2> "${d}/build.err" \
            || { echo "  [FAIL] build ${name}-${side}"; head -20 "${d}/build.err"; rc=1; continue; }
        "${d}/t" > "${d}/out.txt"; e=$?
        [ "${e}" = 0 ] || { echo "  [FAIL] ${name}-${side}: the program exited ${e}"; grep -F '[FAIL]' "${d}/out.txt" | head -5; rc=1; }
    done
    a="${X}/${name}-r1/out.txt"; b="${X}/${name}-r2/out.txt"
    [ -s "${a}" ] && [ -s "${b}" ] || { echo "  [FAIL] ${name}: an output is missing"; rc=1; continue; }
    na="$(grep -vc '^#' "${a}")"; nb="$(grep -vc '^#' "${b}")"
    if diff <(grep -v '^#' "${a}") <(grep -v '^#' "${b}") > "${X}/${name}.diff"; then
        echo "  [PASS] ${name}: ${nb} digests (every field of every scenario, the whole buffer region) EQUAL to round 1's, line by line"
    else
        echo "  [FAIL] ${name}: $(grep -c '^>' "${X}/${name}.diff") of ${nb} digests differ from round 1's (first: $(grep -m1 '^>' "${X}/${name}.diff"))"; rc=1
    fi
    [ "${na}" = "${nb}" ] || { echo "  [FAIL] ${name}: ${na} lines against ${nb}"; rc=1; }
    q="$(sed -n 's/^# quads total //p' "${b}")"
    [ -n "${q}" ] && [ "${q}" -gt 0 ] && echo "  [PASS] ${name}: the quad path ran on ${q} rows in round 2, exactly where every written row is 16-aligned (R2_EXPECT)" \
        || { echo "  [FAIL] ${name}: the quad path never ran (${q:-none}): the identity would be vacuous"; rc=1; }
    q1="$(sed -n 's/^# quads total //p' "${a}")"
    [ "${q1}" = 0 ] || { echo "  [FAIL] ${name}: round 1's build counted quads (${q1})"; rc=1; }
done
[ "${rc}" = 0 ] && echo "run_r2_identity: PASS" || echo "run_r2_identity: FAIL"
exit "${rc}"
