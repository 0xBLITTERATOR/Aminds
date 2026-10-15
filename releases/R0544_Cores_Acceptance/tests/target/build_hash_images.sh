#!/usr/bin/env bash
#
# build_hash_images.sh - R0544 (ADR-0083 D2.4, RATIFIED by Francesco 2026-10-15, "R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco."; specs/cores_acceptance.md 3) - THE TWO HASH IMAGES OF THE BOARD ORACLE'S COVERAGE, and the comparison tools.
#
#   H  r0544-bench-h  -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON   build-r0544-h-capricorn   "Capricorn One (Cydonia).adf"
#   H  r0544-bench-h  -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON   build-r0544-h-wb13        "Wb13_1.adf"
#   cmp  build-r0544-cmp: refexport_new and oracle built from the same commit (host, Release), for tools/board_compare.sh.
# The recipe is R0542's H branch (releases/R0542_Denise_Core1_Board/tests/target/build_bench_images.sh) with the diskette made a loop variable and a NEW image name
# (same length as r0542-bench-h: board_compare.sh reads the build identity `board-hash=on id=<commit>` from the banner, not the name). The sources are a fresh
# `git clone` at the commit, outside every work tree and never written to, so the identity is the commit itself, clean (R0542's recorded deviation from `git archive`).
# Extra check (ADR-0083 D1.7, A-Q1 (vi), Gate 2 C6): the cores code of H is image C's - `git diff --quiet <R0543 flip commit> <commit> -- src include tools third_party reference` must be empty
# (tools/rpi4-baremetal.toolchain.cmake is a build input of the image).
# A4 (b): the recipe is NOT run at R0544 for a sitting; it takes the commit as its parameter and R0546's final commit supplies it. R0544 only proves that it runs (a scratch build).
# Usage:  bash build_hash_images.sh <commit> [out-dir]      (R0544_REPO overrides the repository; out-dir defaults to the repository root, where build-*/ is git-ignored;
#         AMINDS_KICKSTART_ROM and RPI4_TOOLCHAIN_BIN override the ROM (read in place, never copied) and the toolchain)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="${R0544_REPO:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
C="${1:?usage: build_hash_images.sh <commit> [out-dir]}"
OUT="$(cd "${2:-${REPO}}" && pwd)"
FLIP=f4a805f848dae732dac568e0045b410fc274576e          # R0543's flip commit: the F images' tree (image C)
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
COMMIT="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
git -C "${REPO}" cat-file -e "${FLIP}^{commit}" 2>/dev/null || { echo "[FAIL] R0543's flip commit ${FLIP} is not in ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0544_hash.XXXXXX")"            # outside every repository
trap 'rm -rf "${X}"' EXIT
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/src" && git -C "${X}/src" checkout --quiet --detach "${COMMIT}" \
    || { echo "[FAIL] cannot clone ${REPO} at ${COMMIT}"; exit 2; }
[ -z "$(git -C "${X}/src" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/src"
echo "=== R0544 hash images from ${COMMIT} (a clean clone outside every work tree); build directories in ${OUT} ==="
if git -C "${REPO}" diff --quiet "${FLIP}" "${COMMIT}" -- src include tools third_party reference; then
    echo "  [PASS] C: git diff ${FLIP:0:8} ${COMMIT:0:8} -- src include tools third_party reference is empty (H's cores code is image C's)"
else echo "  [FAIL] C: src/include/tools/third_party/reference differ between ${FLIP:0:8} and ${COMMIT:0:8}: H would not be image C's code"; FAIL=1; fi
ROWS=""
for spec in "build-r0544-h-capricorn|Capricorn One (Cydonia).adf" "build-r0544-h-wb13|Wb13_1.adf"; do
    IFS='|' read -r d DISK <<< "${spec}"
    n=r0544-bench-h
    rm -rf "${OUT}/${d}"
    cmake -B "${OUT}/${d}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" \
          "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_IMAGE_NAME=${n}" "-DAMINDS_DISK_IMAGE=${DISK}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
          -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON > "${OUT}/${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -6 "${OUT}/${d}.cfg.log"; exit 2; }
    cmake --build "${OUT}/${d}" -j4 > "${OUT}/${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -6 "${OUT}/${d}.build.log"; exit 2; }
    img="${OUT}/${d}/kernel8.img"; elf="${OUT}/${d}/aminds_rpi4_boot.elf"; ok=1; why=""
    grep -q "R0542 cores: ON" "${OUT}/${d}.cfg.log" || { ok=0; why="${why} [configure line is not 'R0542 cores: ON']"; }
    grep -q "FORCE_WAIT: OFF" "${OUT}/${d}.cfg.log" || { ok=0; why="${why} [FORCE_WAIT is not OFF]"; }
    grep -qa " smp-cores=on" "${img}" || { ok=0; why="${why} [banner lacks smp-cores=on]"; }
    for t in " cores-k=on" " cores-fw=on" "cores-depth=" "smp-bar=on" "smp-fault-test=on" "line-profile=on"; do
        grep -qa -- "${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }
    done
    grep -qa " board-hash=on id=${COMMIT}" "${img}" || { ok=0; why="${why} [banner lacks board-hash=on id=${COMMIT}]"; }
    grep -qa " board-hash=on id=${COMMIT}-dirty" "${img}" && { ok=0; why="${why} [the identity is dirty]"; }
    grep -qaF "disk=${DISK}" "${img}" || { ok=0; why="${why} [banner lacks disk=${DISK}]"; }
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [the image lacks its name ${n}]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] H ${d}: configure 'R0542 cores: ON', FORCE_WAIT OFF; banner smp-cores=on, board-hash=on id=${COMMIT:0:12}... clean, no cores-k/-fw/-depth, smp-bar, smp-fault-test, line-profile; disk=${DISK}" \
                      || { echo "  [FAIL] H ${d}:${why}"; FAIL=1; }
    if bash "${T}/tests/check_den_worker.sh" "${elf}" H > "${OUT}/${d}.w9.log" 2>&1; then echo "  [PASS] H ${d}: check_den_worker.sh (kind H) on the ELF ($(grep -c '\[PASS\] W9-' "${OUT}/${d}.w9.log") rules)"
    else echo "  [FAIL] H ${d}: check_den_worker.sh: $(grep '\[FAIL\]' "${OUT}/${d}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" H > "${OUT}/${d}.w9st.log" 2>&1; then echo "  [PASS] H ${d}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${d}.w9st.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] H ${d}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    ROWS="${ROWS}H ${d} ${n} \"${DISK}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) $(stat -c %s "${elf}") $(sha256sum "${elf}" | cut -d' ' -f1)
"
done
D="${OUT}/build-r0544-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j4 --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "[FAIL] the comparison tools (refexport_new, oracle) did not build: $(tail -3 "${D}.build.log")"; exit 2; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${COMMIT}" ] && echo "  [PASS] build-r0544-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" \
                           || { echo "  [FAIL] build-r0544-cmp: refexport_new --version is '${XID}', not ${COMMIT}"; FAIL=1; }
# Pre-sitting host check (A-Q1 (vii); a smoke test, not part of the verdict): with R0544_ADF_DIR set (the diskettes are read in place), the host exporter runs 3,200 fields of
# each title and board_compare.sh --selftest passes. Off by default (the recipe's own checks above are the build's).
if [ -n "${R0544_ADF_DIR:-}" ]; then
    for spec in "Capricorn One (Cydonia).adf" "Wb13_1.adf"; do
        n="$("${D}/refexport_new" --rom "${ROM}" --adf "${R0544_ADF_DIR}/${spec}" --fields 3200 2>/dev/null | grep -c '^F ')"
        [ "${n}" -ge 3200 ] && echo "  [PASS] host export: ${spec}: ${n} F lines (3,200 fields)" || { echo "  [FAIL] host export: ${spec}: ${n} F lines"; FAIL=1; }
    done
    REFEXPORT_NEW="${D}/refexport_new" ORACLE="${D}/oracle" bash "${T}/tools/board_compare.sh" --selftest > "${D}.cmpst.log" 2>&1 \
        && echo "  [PASS] board_compare.sh --selftest" || { echo "  [FAIL] board_compare.sh --selftest: $(tail -2 "${D}.cmpst.log" | tr '\n' ' ')"; FAIL=1; }
fi
{
    echo "R0544 hash images - commit ${COMMIT}; built $(date -u +%Y-%m-%dT%H:%M:%SZ); comparison tools in ${D}"
    echo "kind directory image-name disk kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
    printf '%s' "${ROWS}"
} | tee "${D}/bench_images_r0544.txt"
[ "${FAIL}" -eq 0 ] && echo "HASH IMAGES OK (written ${D}/bench_images_r0544.txt)" || echo "HASH IMAGES: A CHECK FAILED"
exit "${FAIL}"
