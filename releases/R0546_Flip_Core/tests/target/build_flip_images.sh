#!/usr/bin/env bash
#
# build_flip_images.sh - R0546 (ADR-0084 D8.3, D9, D12, D15.3, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
# A-Q6 b"; specs/flip_core.md 11.1, 12.1, 12.4) - THE IMAGES OF THE SITTINGS, from a COMMITTED CLEAN TREE (`git clone` at the commit, outside every
# work tree, never written to) in FRESH, NAMED build directories (the cache trap of ADR-0082 D2: CMake caches an option on its first configure).
# The Kickstart ROM is read in place by CMake (never copied); a diskette is a NAME in the image (the card holds it), so no ADF is read here.
# Names of equal length (R0539's rule): r0546-bench-c, r0546-bench-m (13 characters).
#
#   GATE 3 PART A builds two arms (Part B adds F, S, H and G; SPEC 11.1):
#     cal  r0546-bench-c  -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON (no ROM, no diskette)            build-r0546-cal
#     M    r0546-bench-m  -DAMINDS_KICKSTART_ROM=<rom> -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF (cores ON, the default),
#                         diskette "State of the Art (Spaceballs).adf"                                                   build-r0546-m-sota
#   Checks, each a PASS/FAIL line: the machine diff against the base is EMPTY (git diff <base> <commit> -- src/machine include reference third_party
#   tools) and the src/hal files changed are a subset of tests/target/declared_hal_files_r0546.txt (SPEC 12.1, 12.4); per image the configure
#   witness "R0546 flip: ON, cut: OFF, cal: ON|OFF", the banner tokens present (flip-core=on; flip-cal=on for cal; smp-cores=on for M) and absent
#   (flip-cut=on; flip-cal=on for M; smp-cores=on, cores-k=on, cores-fw=on, board-hash=on for cal), the name and disk=; the image builds under the
#   global -Wall -Wextra -Werror (a warning fails the build); tools/check_rpi4_boot_image.sh; tests/check_flip_worker.sh and its --selftest (both
#   arms; cal's census must be empty); tests/check_den_worker.sh and its --selftest (M only: the calibration image has no Denise worker). The sizes
#   and sha256 of every kernel8.img and ELF are printed and written to <out-dir>/build-r0546-m-sota/bench_images_r0546.txt (git-ignored).
# Usage:  bash build_flip_images.sh <commit> [out-dir]      (out-dir defaults to the repository root, where build-*/ is ignored); exit non-zero on a FAIL
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_flip_images.sh <commit> [out-dir]}"
OUT="$(cd "${2:-${REPO}}" && pwd)"
BASE=62c53946
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${BENCH_TMP:-${TMPDIR:-/tmp}}/r0546_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0546 build_flip_images.sh: Gate 3 part A's images (cal, M) from ${CC:0:12}, a clean clone outside every work tree; build directories in ${OUT} ==="
# the machine diff and the declared src/hal list
if [ -z "$(git -C "${T}" diff "${BASE}" "${CC}" -- src/machine include reference third_party tools)" ]; then echo "  [PASS] the machine diff: git diff ${BASE} ${CC:0:12} -- src/machine include reference third_party tools is empty"
else echo "  [FAIL] the machine diff is not empty: $(git -C "${T}" diff --stat "${BASE}" "${CC}" -- src/machine include reference third_party tools | tail -1)"; FAIL=1; fi
DECL="${T}/releases/R0546_Flip_Core/tests/target/declared_hal_files_r0546.txt"
OUTSIDE="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | grep -vxF -f <(grep -v '^#' "${DECL}" | sed '/^$/d'))"
if [ -z "${OUTSIDE}" ]; then echo "  [PASS] the src/hal files changed since ${BASE} ($(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | wc -l)) are all in the declared list"
else echo "  [FAIL] src/hal files changed outside the declared list: ${OUTSIDE}"; FAIL=1; fi
build() {   # build <dir> <name> [options...]
    local d="${OUT}/$1" n="$2"; shift 2
    rm -rf "${d}"
    cmake -B "${d}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${d}.cfg.log" 2>&1 || { echo "  [FAIL] configure ${d}: $(grep -m1 -A1 'CMake Error' "${d}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "  [FAIL] build ${d} (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${d}.build.log")"; FAIL=1; return 1; }
    return 0
}
check() {   # check <arm> <dir> <name> <disk> <want-cal ON|OFF> <present tokens> <absent tokens>
    local k="$1" d="$2" n="$3" disk="$4" cal="$5" pres="$6" abs="$7" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf" ok=1 why="" t
    grep -q "R0546 flip: ON, cut: OFF, cal: ${cal}" "${OUT}/${d}.cfg.log" || { ok=0; why="${why} [configure witness is not 'R0546 flip: ON, cut: OFF, cal: ${cal}']"; }
    for t in ${pres}; do grep -qa -- " ${t}" "${img}" || { ok=0; why="${why} [banner lacks ${t}]"; }; done
    for t in ${abs}; do grep -qa -- " ${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }; done
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [banner lacks disk=${disk}]"; }
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [the image lacks its name]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${d}: configure 'R0546 flip: ON, cut: OFF, cal: ${cal}'; banner holds ${pres// /, }; none of ${abs// /, }; disk=${disk}; name ${n}; built under -Wall -Wextra -Werror" \
                      || { echo "  [FAIL] ${k} ${d}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${d}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${d}.bi.log"; then
        echo "  [PASS] ${k} ${d}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${d}.bi.log") PASS; $(grep -o '\.bss is [0-9]* bytes (g_machine [0-9]*; bound \[[0-9]*, [0-9]*)' "${OUT}/${d}.bi.log" | head -1))"
    else echo "  [FAIL] ${k} ${d}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${d}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" "${elf}" > "${OUT}/${d}.fscan.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_flip_worker.sh F1-F10 ($(grep -o 'static chain from smp_flip_worker_main is [0-9]* bytes' "${OUT}/${d}.fscan.log"); census: $(grep -o 'census (image kind [a-z]*): .*' "${OUT}/${d}.fscan.log" | cut -c1-90))"
    else echo "  [FAIL] ${k} ${d}: check_flip_worker.sh: $(grep '\[FAIL\]' "${OUT}/${d}.fscan.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" --selftest "${elf}" > "${OUT}/${d}.fscanst.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_flip_worker.sh --selftest ($(grep -c 'selftest: mutant' "${OUT}/${d}.fscanst.log") mutants, each failing its rule alone; the identity case passes)"
    else echo "  [FAIL] ${k} ${d}: check_flip_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.fscanst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if [ "${k}" = M ]; then
        if bash "${T}/tests/check_den_worker.sh" "${elf}" C > "${OUT}/${d}.w9.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_den_worker.sh (kind C), unchanged ($(grep -c '\[PASS\] W9-' "${OUT}/${d}.w9.log") rules)"
        else echo "  [FAIL] ${k} ${d}: check_den_worker.sh: $(grep '\[FAIL\]' "${OUT}/${d}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" C > "${OUT}/${d}.w9st.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${d}.w9st.log") mutants killed, each by its rule alone)"
        else echo "  [FAIL] ${k} ${d}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    fi
}
ROWS=""
if build build-r0546-cal r0546-bench-c -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON; then
    check cal build-r0546-cal r0546-bench-c "Wb13_1.adf" ON "smp=on flip-core=on flip-cal=on" "flip-cut=on smp-cores=on cores-k=on cores-fw=on board-hash=on"
    ROWS="${ROWS}cal build-r0546-cal r0546-bench-c (none)\n"
fi
if build build-r0546-m-sota r0546-bench-m "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF; then
    check M build-r0546-m-sota r0546-bench-m "${SOTA}" OFF "smp=on smp-cores=on flip-core=on" "flip-cut=on flip-cal=on cores-k=on cores-fw=on board-hash=on"
    ROWS="${ROWS}M build-r0546-m-sota r0546-bench-m ${SOTA}\n"
fi
TAB="${OUT}/build-r0546-m-sota/bench_images_r0546.txt"
{
  echo "# R0546 Gate 3 part A images, from ${CC} (a clean clone); kernel8.img and ELF sizes and sha256"
  printf "${ROWS}" | while read -r arm dir name disk; do
      [ -n "${arm}" ] || continue
      printf "%s %s %s kernel8.img %s %s ELF %s %s disk=%s\n" "${arm}" "${dir}" "${name}" "$(stat -c %s "${OUT}/${dir}/kernel8.img")" "$(sha256sum "${OUT}/${dir}/kernel8.img" | cut -d' ' -f1)" \
             "$(stat -c %s "${OUT}/${dir}/aminds_rpi4_boot.elf")" "$(sha256sum "${OUT}/${dir}/aminds_rpi4_boot.elf" | cut -d' ' -f1)" "${disk}"
  done
} > "${X}/tab"
[ -d "${OUT}/build-r0546-m-sota" ] && cp "${X}/tab" "${TAB}"
echo "--- the images (also in ${TAB})"; sed 's/^/  /' "${X}/tab"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL CHECKS PASS' || echo 'FAILURES above') ==="
exit "${FAIL}"
