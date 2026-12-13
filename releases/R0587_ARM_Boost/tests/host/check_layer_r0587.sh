#!/usr/bin/env bash
# check_layer_r0587.sh - R0587 Gate 3, T-AB2 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13, "a: ratifico (Recommended)"; specs/spec.md AB-3.1, section 4 T-AB2). Model in force: Sonnet 5.5.
# The twenty-sixth layer of the declared-text chain: tests/check_smp_barrier.sh B12 (the untouched set, config.txt read through tests/r0542_frozen_view.py) must
#   (1) PASS on the tree (the layer is there: R0587's declared patch, pinned by sha256, reverse-applied first),
#   (2) FAIL in a scratch root where releases/R0587_ARM_Boost/tests/host/declared is absent (without the layer; every other file is a symlink to the tree's),
#   (3) FAIL in a scratch root where the patch differs from its pin (one appended line).
# The two mutation runners (R0536 mutate_smp_bar.sh, R0543 mutate_default_flip.sh) run their unmutated copy first; they are in the verify and are run alone by the Gate 3 record.
# usage: check_layer_r0587.sh      exit 0 iff (1) passes and (2), (3) fail on B12 only for the declared reason
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0587_layer.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
b12() {   # b12 <root> : prints the B12 line, returns 0 iff it is [PASS]
    local l
    l="$(BAR_ROOT="$1" BAR_GIT="${ROOT}" BAR_SKIP_RUN=B8run,B13fire SMP_BUILD_DIR= BAR_KSMP_BUILD_DIR= bash "${ROOT}/tests/check_smp_barrier.sh" 2>&1 | grep -a '^  \[\(PASS\|FAIL\)\] B12:' | head -1)"
    echo "    ${l:0:230}"
    LAST="${l}"
    case "${l}" in *"[PASS]"*|"PASS"*) return 0;; esac
    return 1
}
scratch() {   # scratch <dir> <mode: absent|tampered>
    local d="$1" r
    mkdir -p "${d}/releases"
    for e in src include third_party tools firmware reference tests CMakeLists.txt; do [ -e "${ROOT}/${e}" ] && ln -s "${ROOT}/${e}" "${d}/${e}"; done
    for r in "${ROOT}"/releases/*; do [ "$(basename "$r")" = R0587_ARM_Boost ] || ln -s "$r" "${d}/releases/$(basename "$r")"; done
    mkdir -p "${d}/releases/R0587_ARM_Boost/tests/host"
    if [ "$2" = tampered ]; then
        mkdir -p "${d}/releases/R0587_ARM_Boost/tests/host/declared"
        { cat "${ROOT}/releases/R0587_ARM_Boost/tests/host/declared/src__hal__rpi4__config.txt.patch"; echo "# tampered"; } > "${d}/releases/R0587_ARM_Boost/tests/host/declared/src__hal__rpi4__config.txt.patch"
    fi
}
rc=0
echo "=== R0587 T-AB2 check_layer_r0587: B12 with the twenty-sixth layer, without it, and with it tampered ==="
echo "  (1) the tree, the layer present:"
if b12 "${ROOT}"; then echo "  [PASS] (1) B12 passes with the layer"; else echo "  [FAIL] (1) B12 fails on the tree"; rc=1; fi
scratch "${X}/absent" absent
echo "  (2) the layer's declared directory absent:"
if b12 "${X}/absent" || ! case "${LAST}" in *"src/hal/rpi4/config.txt differs from the base"*) true;; *) false;; esac; then echo "  [FAIL] (2) B12 PASSED without the layer, or failed for another reason"; rc=1; else echo "  [PASS] (2) B12 fails without the layer"; fi
scratch "${X}/tampered" tampered
echo "  (3) the patch differs from its pin:"
if b12 "${X}/tampered" || ! case "${LAST}" in *"src/hal/rpi4/config.txt differs from the base"*) true;; *) false;; esac; then echo "  [FAIL] (3) B12 PASSED with a tampered patch, or failed for another reason"; rc=1; else echo "  [PASS] (3) B12 fails with a patch that differs from its pin"; fi
[ "${rc}" = 0 ] && echo "check_layer_r0587: PASS" || echo "check_layer_r0587: FAIL"
exit "${rc}"
