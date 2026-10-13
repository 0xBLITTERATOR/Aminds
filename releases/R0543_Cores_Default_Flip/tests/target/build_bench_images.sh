#!/usr/bin/env bash
#
# build_bench_images.sh - R0543 (ADR-0082 D5, RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.";
# specs/cores_default_flip.md 8.1) - THE IMAGES OF THE SITTING. Names of equal length (R0539's rule): r0543-bench-s and r0543-bench-f (13 characters).
# The diskette is a configure-time name, so one image per (arm, title). All from COMMITTED CLEAN TREES by `git clone` at the commit, outside every work
# tree and never written to, in FRESH, NAMED build directories (the cache trap of D2: CMake caches an option on its first configure).
#
#   S  x3  the BASE commit (main before the flip)   ROM, -DAMINDS_IMAGE_NAME=r0543-bench-s -DAMINDS_DISK_IMAGE=<disk> -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
#                                                   (no cores option: the base default is OFF)                 build-r0543-s-{sota,capricorn,wb13}
#   F  x3  the FLIP commit                          the same with r0543-bench-f, NO cores option (the computed default)   build-r0543-f-{sota,capricorn,wb13}
#   T      the FLIP commit                          the same with the diskette wbtest.adf (the write test)          build-r0543-f-wbtest
#   O  x2  the FLIP commit                          the same with "Bubble Bobble.adf" and "MonkIsla_orig.adf" (optional boots)   build-r0543-f-{bubble,monkisla}
#   X      the FLIP commit with -DAMINDS_SMP_CORES=OFF and the S recipe for State of the Art: kernel8.img and ELF must be cmp-identical to build-r0543-s-sota
#          (V6: "the S image is the flip commit with one flag"; this is what lets the sitting say the S arm is today's image and the F arm is image C)
#                                                   build-r0543-x-sota
# Checks, per image (each a PASS/FAIL line): the configure prints `R0542 cores: ON` (F, T, O) or `R0542 cores: OFF` (S, X); the banner holds ` smp-cores=on` (F, T, O)
# or does not (S, X); none holds ` cores-k=on`, ` cores-fw=on`, `board-hash=on`, `cores-depth=`, `smp-bar=on`, `smp-fault-test=on`; `disk=<name>`;
# tools/check_rpi4_boot_image.sh (the flip tree's, amended) passes on the ELF; tests/check_den_worker.sh <elf> C and its --selftest, and
# tests/check_cores_board_structure.sh <elf> and its --selftest, on every F, T and O ELF. The sizes and sha256 of every kernel8.img and ELF are printed for the run
# sheet and written to <out-dir>/build-r0543-f-sota/bench_images_r0543.txt (inside a git-ignored build-*/). The comparison tools (refexport_new, oracle) are NOT
# built: no board_compare.sh is run (D8). Exit non-zero on any failed check.
# Usage:  bash build_bench_images.sh <flip-commit> <base-commit> [out-dir]     (out-dir defaults to the repository root, where build-*/ is ignored by git)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
FC="${1:?usage: build_bench_images.sh <flip-commit> <base-commit> [out-dir]}"
BC="${2:?usage: build_bench_images.sh <flip-commit> <base-commit> [out-dir]}"
OUT="$(cd "${3:-${REPO}}" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
FCOMMIT="$(git -C "${REPO}" rev-parse --verify "${FC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${FC} is not a commit of ${REPO}"; exit 2; }
BCOMMIT="$(git -C "${REPO}" rev-parse --verify "${BC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BC} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${BENCH_TMP:-${TMPDIR:-/tmp}}/r0543_bench.XXXXXX")"            # outside every repository
trap 'rm -rf "${X}"' EXIT
clone() {   # clone <commit> <dir>
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "$2" && git -C "$2" checkout --quiet --detach "$1" || { echo "[FAIL] cannot clone ${REPO} at $1"; exit 2; }
    [ -z "$(git -C "$2" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone at $1 is not clean"; exit 2; }
}
clone "${FCOMMIT}" "${X}/flip"; clone "${BCOMMIT}" "${X}/base"
echo "=== R0543 sitting images: F from ${FCOMMIT:0:12} (the flip), S from ${BCOMMIT:0:12} (main before the flip); clean clones outside every work tree; build directories in ${OUT} ==="
build() {   # build <tree> <dir> <image-name> <disk> [extra options...]
    local t="$1" d="${OUT}/$2" n="$3" disk="$4"; shift 4
    rm -rf "${d}"
    cmake -B "${d}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" \
          "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_IMAGE_NAME=${n}" "-DAMINDS_DISK_IMAGE=${disk}" \
          -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -6 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -6 "${d}.build.log"; exit 2; }
}
ROWS=""
check_image() {   # check_image <arm S|F|T|O|X> <dir> <name> <disk>
    local k="$1" d="$2" n="$3" disk="$4" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf" ok=1 why=""
    case "${k}" in
        S|X) grep -q 'R0542 cores: OFF' "${OUT}/${d}.cfg.log" || { ok=0; why="${why} [configure line is not 'R0542 cores: OFF']"; }
             grep -qa ' smp-cores=on' "${img}" && { ok=0; why="${why} [banner holds smp-cores=on]"; };;
        *)   grep -q 'R0542 cores: ON' "${OUT}/${d}.cfg.log" || { ok=0; why="${why} [configure line is not 'R0542 cores: ON']"; }
             grep -qa ' smp-cores=on' "${img}" || { ok=0; why="${why} [banner lacks smp-cores=on]"; };;
    esac
    for t in ' cores-k=on' ' cores-fw=on' 'board-hash=on' 'cores-depth=' 'smp-bar=on' 'smp-fault-test=on'; do
        grep -qa -- "${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }
    done
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [banner lacks disk=${disk}]"; }
    grep -qaF "IMAGE: ${n} [" "${img}" || { ok=0; why="${why} [banner lacks the image name ${n}]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${d}: $([ "${k}" = S -o "${k}" = X ] && echo "configure 'R0542 cores: OFF', no smp-cores token" || echo "configure 'R0542 cores: ON', banner holds smp-cores=on"); no cores-k, cores-fw, board-hash, cores-depth, smp-bar, smp-fault-test; disk=${disk}; name ${n}" \
                      || { echo "  [FAIL] ${k} ${d}:${why}"; FAIL=1; }
    if bash "${X}/flip/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${d}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${d}.bi.log"; then
        echo "  [PASS] ${k} ${d}: tools/check_rpi4_boot_image.sh on the ELF ($(grep -c '\[PASS\]' "${OUT}/${d}.bi.log") PASS, 0 FAIL; $(grep -o '\.bss is [0-9]* bytes (g_machine [0-9]*; bound \[[0-9]*, [0-9]*)' "${OUT}/${d}.bi.log" | head -1))"
    else echo "  [FAIL] ${k} ${d}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${d}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    case "${k}" in F|T|O)
        if bash "${X}/flip/tests/check_den_worker.sh" "${elf}" C > "${OUT}/${d}.w9.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_den_worker.sh (kind C) on the ELF ($(grep -c '\[PASS\] W9-' "${OUT}/${d}.w9.log") rules)"
        else echo "  [FAIL] ${k} ${d}: check_den_worker.sh C: $(grep '\[FAIL\]' "${OUT}/${d}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${X}/flip/tests/check_den_worker.sh" --selftest "${elf}" C > "${OUT}/${d}.w9st.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${d}.w9st.log") mutants killed, each by its rule alone)"
        else echo "  [FAIL] ${k} ${d}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${X}/flip/tests/check_cores_board_structure.sh" "${elf}" > "${OUT}/${d}.cbs.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_cores_board_structure.sh on the ELF ($(grep -c '\[PASS\] S' "${OUT}/${d}.cbs.log") rules)"
        else echo "  [FAIL] ${k} ${d}: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${OUT}/${d}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${X}/flip/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${OUT}/${d}.cbsst.log" 2>&1; then echo "  [PASS] ${k} ${d}: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${OUT}/${d}.cbsst.log") mutants killed)"
        else echo "  [FAIL] ${k} ${d}: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi;;
    esac
    ROWS="${ROWS}${k} ${d} ${n} \"${disk}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) $(stat -c %s "${elf}") $(sha256sum "${elf}" | cut -d' ' -f1)
"
}
for spec in "S|build-r0543-s-sota|r0543-bench-s|${SOTA}|base" "S|build-r0543-s-capricorn|r0543-bench-s|${CAPR}|base" "S|build-r0543-s-wb13|r0543-bench-s|${WB13}|base" \
            "F|build-r0543-f-sota|r0543-bench-f|${SOTA}|flip" "F|build-r0543-f-capricorn|r0543-bench-f|${CAPR}|flip" "F|build-r0543-f-wb13|r0543-bench-f|${WB13}|flip" \
            "T|build-r0543-f-wbtest|r0543-bench-f|wbtest.adf|flip" "O|build-r0543-f-bubble|r0543-bench-f|Bubble Bobble.adf|flip" "O|build-r0543-f-monkisla|r0543-bench-f|MonkIsla_orig.adf|flip"; do
    IFS='|' read -r k d n disk tree <<< "${spec}"
    build "${X}/${tree}" "${d}" "${n}" "${disk}"
    check_image "${k}" "${d}" "${n}" "${disk}"
done
# V6: the flip commit with one flag is the S image, byte for byte
build "${X}/flip" build-r0543-x-sota r0543-bench-s "${SOTA}" -DAMINDS_SMP_CORES=OFF
check_image X build-r0543-x-sota r0543-bench-s "${SOTA}"
okx=1; for f in kernel8.img aminds_rpi4_boot.elf; do cmp -s "${OUT}/build-r0543-x-sota/${f}" "${OUT}/build-r0543-s-sota/${f}" || okx=0; done
[ "${okx}" -eq 1 ] && echo "  [PASS] V6: the flip commit with -DAMINDS_SMP_CORES=OFF (build-r0543-x-sota) and main before the flip (build-r0543-s-sota) give cmp-identical kernel8.img ($(stat -c %s "${OUT}/build-r0543-s-sota/kernel8.img") bytes) and ELF: the S arm is the flip commit with one flag" \
                   || { echo "  [FAIL] V6: build-r0543-x-sota differs from build-r0543-s-sota"; FAIL=1; }
{
    echo "R0543 sitting images - F, T, O, X from ${FCOMMIT}; S from ${BCOMMIT}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "V6: build-r0543-x-sota (flip commit, -DAMINDS_SMP_CORES=OFF) vs build-r0543-s-sota (main before the flip): kernel8.img and ELF cmp-identical = $([ "${okx}" -eq 1 ] && echo yes || echo NO)"
    echo "arm directory image-name disk kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
    printf '%s' "${ROWS}"
} | tee "${OUT}/build-r0543-f-sota/bench_images_r0543.txt"
[ "${FAIL}" -eq 0 ] && echo "BENCH IMAGES OK (written ${OUT}/build-r0543-f-sota/bench_images_r0543.txt)" || echo "BENCH IMAGES: A CHECK FAILED"
exit "${FAIL}"
