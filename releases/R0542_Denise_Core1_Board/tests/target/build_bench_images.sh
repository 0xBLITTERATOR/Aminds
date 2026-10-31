#!/usr/bin/env bash
#
# build_bench_images.sh - R0542 (ADR-0081 D6.4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 4.7) - THE IMAGES OF SITTING (b), Part A: H and W (sat), C (built and scanned, not sat); and, with --k
# (R0542 Part B), THE IMAGES OF SITTING (c): K twice, one per diskette.
#
#   H  r0542-bench-h  -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON                              build-r0542-h-sota   (boots 1-2)
#   W  r0542-bench-w  -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON  build-r0542-w-sota   (boots 3-4)
#   C  r0542-bench-c  -DAMINDS_SMP_CORES=ON                                                     build-r0542-c-sota   (not sat)
#   every one with the Kickstart ROM (read in place), the diskette "State of the Art (Spaceballs).adf" (a configure-time name),
#   -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF (the recipe of the earlier sittings), from ONE committed tree.
#   cmp  build-r0542-cmp: refexport_new and oracle built from the same tree (host, Release), for board_compare.sh at Gate 4 - the tool
#        refuses an exporter whose build identity differs from the capture's (R0522's build-r0522-cmp precedent).
#
# DEVIATION FROM SPEC 4.7, recorded: the spec's recipe extracts the sources with `git archive`; an archive has no .git, so
# tools/build_identity.cmake gives the H and W images the identity "unknown-dirty", which tools/board_compare.sh refuses (and accepts only
# as NOT ADMISSIBLE with AMINDS_BOARD_COMPARE_ALLOW_DIRTY). The sources are therefore a fresh `git clone` of this repository checked out
# at the commit, outside every work tree and never written to: the images and the comparison tools then carry the commit itself as their
# identity, clean.
#
# Checks, per image: the configure prints "R0542 cores: ON" (and FORCE_WAIT: ON for W only); the image holds ' smp-cores=on', H and W
# ' board-hash=on id=<commit>' without -dirty, W alone ' cores-fw=on', none ' cores-k=on'; tests/check_den_worker.sh passes on the ELF and
# its --selftest kills every mutant; and refexport_new --version prints the same identity. Prints, for the run sheet, each kernel8.img's
# size and sha256, and writes them to <out-dir>/build-r0542-cmp/bench_images_r0542.txt - inside a build-*/ directory, which git ignores:
# nothing is written to the out-dir itself but the build-r0542-* directories and their build-r0542-*.log files (also ignored).
# --k (R0542 Part B, sitting (c); ADR-0081 D6.4, D10; SPEC 4.7's two K lines): builds ONLY the tripwire images, from the same kind of clean
# clone and with the same recipe, and touches no other directory (not build-r0542-h-sota, -w-sota, -c-sota or -cmp: sitting (c) needs no
# comparison tools, its rule script reads the captures alone):
#   K  r0542-bench-k  -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON  build-r0542-k-capricorn  "Capricorn One (Cydonia).adf"     (boots 1-2)
#   K  r0542-bench-k  -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON  build-r0542-k-sota       "State of the Art (Spaceballs).adf" (boot 3)
# Checks, per K image: the configure prints "R0542 cores: ON, K: ON, FORCE_WAIT: OFF"; the image holds ' smp-cores=on' and ' cores-k=on',
# no ' cores-fw=on', no 'board-hash=on', and its diskette's name; tests/check_den_worker.sh (kind K) passes and its --selftest kills every
# mutant; tests/check_cores_board_structure.sh passes on the ELF (S1: no wfe/wfi on core 0's path; S4: the pair two functions) and its
# --selftest kills every mutant. The table of sizes and sha256 goes to <out-dir>/build-r0542-k-capricorn/bench_images_r0542_k.txt.
# --w2 (R0542 A1: ADR-0081 Amendment A1 D21, D22.6, RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4
# a."): builds ONLY the NEW W image (working depth 32 and the hold) and ITS comparison tools, into new directories, and touches no other
# (not build-r0542-h-sota, -w-sota, -c-sota, -cmp or -k-*: the evidence of sittings (b) and (c)):
#   W  r0542-bench-w  -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON  build-r0542-w2-sota  (the new W pair)
#   cmp  build-r0542-w2-cmp: refexport_new and oracle from the same commit - the new W captures carry this commit's id, the H captures
#        63fee210's, and board_compare.sh admits a capture only against an exporter of its own id: two exporter builds (A1 D22.6).
# Checks: the configure prints "R0542 cores: ON, K: OFF, FORCE_WAIT: ON" and defines AM_DEN_DEPTH=32u on the C compiles; the image holds
# ' smp-cores=on cores-fw=on cores-depth=32', ' board-hash=on id=<commit>' clean, no ' cores-k=on'; check_den_worker.sh (kind W) and its
# --selftest; check_cores_board_structure.sh on the ELF (S1: no wfe/wfi on core 0's path) and its --selftest; refexport_new --version.
# The table goes to <out-dir>/build-r0542-w2-sota/bench_images_r0542_w2.txt (image and ELF bytes and sha256).
# R0542 A1 also adds to the default mode: W's image must hold ' cores-depth=32' and its flags AM_DEN_DEPTH=32u; H and C neither.
# [Amended by R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.3): from the freeze the ROM with -DAMINDS_SMP_CORES=ON computes the flip core ON; recipe
#  C means image C, so it types -DAMINDS_FLIP_CORE=OFF (D16.3's rule). At a commit before R0546 CMake notes the variable unused and the image is
#  the same; H, W and K compute the flip core OFF (BOARD_HASH, CORES_K are deny terms) and are not touched.]
# Usage:  bash build_bench_images.sh <commit> [out-dir] [--k|--w2]     (out-dir defaults to the repository root, where build-*/ is ignored by git)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
KONLY=0; W2ONLY=0; ARGS=()
for a in "$@"; do if [ "${a}" = "--k" ]; then KONLY=1; elif [ "${a}" = "--w2" ]; then W2ONLY=1; else ARGS+=("${a}"); fi; done
C="${ARGS[0]:?usage: build_bench_images.sh <commit> [out-dir] [--k|--w2]}"
OUT="$(cd "${ARGS[1]:-${REPO}}" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
COMMIT="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_bench.XXXXXX")"            # outside every repository
trap 'rm -rf "${X}"' EXIT
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/src" && git -C "${X}/src" checkout --quiet --detach "${COMMIT}" \
    || { echo "[FAIL] cannot clone ${REPO} at ${COMMIT}"; exit 2; }
[ -z "$(git -C "${X}/src" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/src"
DISK="${SOTA}"

build() {   # build <kind> <dir> <image-name> <extra options...>   (the diskette: ${DISK})
    local k="$1" d="${OUT}/$2" n="$3"; shift 3
    rm -rf "${d}"
    cmake -B "${d}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" \
          "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_IMAGE_NAME=${n}" "-DAMINDS_DISK_IMAGE=${DISK}" \
          -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -6 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -6 "${d}.build.log"; exit 2; }
}
if [ "${KONLY}" -eq 1 ]; then
    echo "=== R0542 sitting (c) images (--k) from ${COMMIT} (a clean clone outside every work tree); build directories in ${OUT} ==="
    ROWS=""
    for spec in "K|build-r0542-k-capricorn|r0542-bench-k|Capricorn One (Cydonia).adf" "K|build-r0542-k-sota|r0542-bench-k|${SOTA}"; do
        IFS='|' read -r k d n DISK <<< "${spec}"
        build "${k}" "${d}" "${n}" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
        img="${OUT}/${d}/kernel8.img"; elf="${OUT}/${d}/aminds_rpi4_boot.elf"
        sha="$(sha256sum "${img}" | cut -d' ' -f1)"; size="$(stat -c %s "${img}")"
        esha="$(sha256sum "${elf}" | cut -d' ' -f1)"; esize="$(stat -c %s "${elf}")"
        ok=1
        grep -q "R0542 cores: ON, K: ON, FORCE_WAIT: OFF" "${OUT}/${d}.cfg.log" || ok=0
        grep -qa " smp-cores=on" "${img}" || ok=0
        grep -qa " cores-k=on" "${img}" || ok=0
        grep -qa " cores-fw=on" "${img}" && ok=0
        grep -qa "cores-depth=" "${img}" && ok=0   # R0542 A1: the working-depth token is W's alone
        grep -qa "board-hash=on" "${img}" && ok=0
        grep -qaF "disk=${DISK}" "${img}" || ok=0
        [ "${ok}" -eq 1 ] && echo "  [PASS] K ${d}: configure 'R0542 cores: ON, K: ON, FORCE_WAIT: OFF'; banner smp-cores=on cores-k=on, no cores-fw, no board-hash; disk=${DISK}" \
                          || { echo "  [FAIL] K ${d}: the configure line or the banner tokens are not the K image's"; FAIL=1; }
        if bash "${T}/tests/check_den_worker.sh" "${elf}" K > "${OUT}/${d}.w9.log" 2>&1; then echo "  [PASS] K ${d}: check_den_worker.sh W1-W9 on the ELF ($(grep -c '\[PASS\] W9-' "${OUT}/${d}.w9.log") rules; $(grep -o 'static stack chain[^(]*' "${OUT}/${d}.w9.log" | head -1))"
        else echo "  [FAIL] K ${d}: check_den_worker.sh: $(grep '\[FAIL\]' "${OUT}/${d}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" K > "${OUT}/${d}.w9st.log" 2>&1; then echo "  [PASS] K ${d}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${d}.w9st.log") mutants killed, each by its rule alone)"
        else echo "  [FAIL] K ${d}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_cores_board_structure.sh" "${elf}" > "${OUT}/${d}.cbs.log" 2>&1; then echo "  [PASS] K ${d}: check_cores_board_structure.sh on the ELF ($(grep -c '\[PASS\] S' "${OUT}/${d}.cbs.log") rules)"
        else echo "  [FAIL] K ${d}: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${OUT}/${d}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${OUT}/${d}.cbsst.log" 2>&1; then echo "  [PASS] K ${d}: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${OUT}/${d}.cbsst.log") mutants killed, each by its rule alone)"
        else echo "  [FAIL] K ${d}: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        ROWS="${ROWS}K ${d} ${n} ${size} ${sha} ${esize} ${esha}
"
    done
    {
        echo "R0542 sitting (c) images - commit ${COMMIT}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
        echo "kind directory image-name kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
        printf '%s' "${ROWS}"
    } | tee "${OUT}/build-r0542-k-capricorn/bench_images_r0542_k.txt"
    [ "${FAIL}" -eq 0 ] && echo "K BENCH IMAGES OK (written ${OUT}/build-r0542-k-capricorn/bench_images_r0542_k.txt)" || echo "K BENCH IMAGES: A CHECK FAILED"
    exit "${FAIL}"
fi
if [ "${W2ONLY}" -eq 1 ]; then
    echo "=== R0542 A1 the new W image (--w2) from ${COMMIT} (a clean clone outside every work tree); build directories in ${OUT} ==="
    d=build-r0542-w2-sota; n=r0542-bench-w
    build W "${d}" "${n}" -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON
    img="${OUT}/${d}/kernel8.img"; elf="${OUT}/${d}/aminds_rpi4_boot.elf"
    sha="$(sha256sum "${img}" | cut -d' ' -f1)"; size="$(stat -c %s "${img}")"
    esha="$(sha256sum "${elf}" | cut -d' ' -f1)"; esize="$(stat -c %s "${elf}")"
    ok=1
    grep -q "R0542 cores: ON, K: OFF, FORCE_WAIT: ON" "${OUT}/${d}.cfg.log" || ok=0
    grep -q '^C_DEFINES = .*-DAM_DEN_DEPTH=32u' "${OUT}/${d}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" || ok=0
    grep -qa " smp-cores=on cores-fw=on cores-depth=32 " "${img}" || ok=0
    grep -qa " cores-k=on" "${img}" && ok=0
    grep -qa " board-hash=on id=${COMMIT}" "${img}" || ok=0
    grep -qa " board-hash=on id=${COMMIT}-dirty" "${img}" && ok=0
    grep -qaF "disk=${DISK}" "${img}" || ok=0
    [ "${ok}" -eq 1 ] && echo "  [PASS] W ${d}: configure 'R0542 cores: ON, K: OFF, FORCE_WAIT: ON', AM_DEN_DEPTH=32u on the C compiles; banner smp-cores=on cores-fw=on cores-depth=32, no cores-k; identity ${COMMIT:0:12}..., clean; disk=${DISK}" \
                      || { echo "  [FAIL] W ${d}: the configure line, the definitions or the banner tokens are not the new W image's"; FAIL=1; }
    if bash "${T}/tests/check_den_worker.sh" "${elf}" W > "${OUT}/${d}.w9.log" 2>&1; then echo "  [PASS] W: check_den_worker.sh W1-W9 on the ELF ($(grep -c '\[PASS\] W9-' "${OUT}/${d}.w9.log") rules; $(grep -o 'static stack chain[^(]*' "${OUT}/${d}.w9.log" | head -1))"
    else echo "  [FAIL] W: check_den_worker.sh: $(grep '\[FAIL\]' "${OUT}/${d}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" W > "${OUT}/${d}.w9st.log" 2>&1; then echo "  [PASS] W: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${d}.w9st.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] W: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" "${elf}" > "${OUT}/${d}.cbs.log" 2>&1; then echo "  [PASS] W: check_cores_board_structure.sh on the ELF ($(grep -c '\[PASS\] S' "${OUT}/${d}.cbs.log") rules)"
    else echo "  [FAIL] W: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${OUT}/${d}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${OUT}/${d}.cbsst.log" 2>&1; then echo "  [PASS] W: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${OUT}/${d}.cbsst.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] W: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    D="${OUT}/build-r0542-w2-cmp"; rm -rf "${D}"
    cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j4 --target refexport_new oracle > "${D}.build.log" 2>&1 \
        || { echo "[FAIL] the comparison tools (refexport_new, oracle) did not build: $(tail -3 "${D}.build.log")"; exit 2; }
    XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
    [ "${XID}" = "${COMMIT}" ] && echo "  [PASS] build-r0542-w2-cmp: refexport_new --version is ${XID:0:12}..., the new W image's identity" \
                               || { echo "  [FAIL] build-r0542-w2-cmp: refexport_new --version is '${XID}', not ${COMMIT}"; FAIL=1; }
    {
        echo "R0542 A1 the new W image - commit ${COMMIT}; built $(date -u +%Y-%m-%dT%H:%M:%SZ); comparison tools in ${D}"
        echo "kind directory image-name kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
        echo "W ${d} ${n} ${size} ${sha} ${esize} ${esha}"
    } | tee "${OUT}/${d}/bench_images_r0542_w2.txt"
    [ "${FAIL}" -eq 0 ] && echo "W2 BENCH IMAGE OK (written ${OUT}/${d}/bench_images_r0542_w2.txt)" || echo "W2 BENCH IMAGE: A CHECK FAILED"
    exit "${FAIL}"
fi
echo "=== R0542 sitting (b) images from ${COMMIT} (a clean clone outside every work tree); build directories in ${OUT} ==="
ROWS=""
for spec in "H|build-r0542-h-sota|r0542-bench-h|-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON" \
            "W|build-r0542-w-sota|r0542-bench-w|-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON" \
            "C|build-r0542-c-sota|r0542-bench-c|-DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=OFF"; do   # [R0546 Gate 5, ADR-0084 D16.3: image C types the flip core off; a tree before R0546 notes an unused variable]
    IFS='|' read -r k d n opts <<< "${spec}"
    # shellcheck disable=SC2086
    build "${k}" "${d}" "${n}" ${opts}
    img="${OUT}/${d}/kernel8.img"; elf="${OUT}/${d}/aminds_rpi4_boot.elf"
    sha="$(sha256sum "${img}" | cut -d' ' -f1)"; size="$(stat -c %s "${img}")"
    ok=1
    grep -q "R0542 cores: ON" "${OUT}/${d}.cfg.log" || ok=0
    if [ "${k}" = W ]; then grep -q "FORCE_WAIT: ON" "${OUT}/${d}.cfg.log" || ok=0; else grep -q "FORCE_WAIT: OFF" "${OUT}/${d}.cfg.log" || ok=0; fi
    grep -qa " smp-cores=on" "${img}" || ok=0
    grep -qa " cores-k=on" "${img}" && ok=0
    if [ "${k}" = W ]; then grep -qa " cores-fw=on" "${img}" || ok=0; else grep -qa " cores-fw=on" "${img}" && ok=0; fi
    # R0542 A1 (ADR-0081 Amendment A1 D21.2, D18.2): W's banner says its working depth and its units define it; H and C neither
    if [ "${k}" = W ]; then grep -qa " cores-depth=32" "${img}" || ok=0; grep -q -- '-DAM_DEN_DEPTH=32u' "${OUT}/${d}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" || ok=0
    else grep -qa "cores-depth=" "${img}" && ok=0; grep -q -- 'AM_DEN_DEPTH' "${OUT}/${d}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" && ok=0; fi
    if [ "${k}" != C ]; then
        grep -qa " board-hash=on id=${COMMIT}" "${img}" || ok=0
        grep -qa " board-hash=on id=${COMMIT}-dirty" "${img}" && ok=0
    else
        grep -qa "board-hash=on" "${img}" && ok=0
    fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${d}: configure 'R0542 cores: ON'; banner tokens as the kind needs$([ "${k}" != C ] && echo "; identity ${COMMIT:0:12}..., clean")" \
                      || { echo "  [FAIL] ${k} ${d}: the configure line or the banner tokens are not the kind's"; FAIL=1; }
    if bash "${T}/tests/check_den_worker.sh" "${elf}" "${k}" > "${OUT}/${d}.w9.log" 2>&1; then echo "  [PASS] ${k}: check_den_worker.sh W1-W9 on the ELF ($(grep -c '\[PASS\] W9-' "${OUT}/${d}.w9.log") rules; $(grep -o 'static stack chain[^(]*' "${OUT}/${d}.w9.log" | head -1))"
    else echo "  [FAIL] ${k}: check_den_worker.sh: $(grep '\[FAIL\]' "${OUT}/${d}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" "${k}" > "${OUT}/${d}.w9st.log" 2>&1; then echo "  [PASS] ${k}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${d}.w9st.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] ${k}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${d}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    ROWS="${ROWS}${k} ${d} ${n} ${size} ${sha}
"
done
# the comparison's tools, from the same tree
D="${OUT}/build-r0542-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j4 --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "[FAIL] the comparison tools (refexport_new, oracle) did not build: $(tail -3 "${D}.build.log")"; exit 2; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${COMMIT}" ] && echo "  [PASS] build-r0542-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" \
                           || { echo "  [FAIL] build-r0542-cmp: refexport_new --version is '${XID}', not ${COMMIT}"; FAIL=1; }
{
    echo "R0542 sitting (b) images - commit ${COMMIT}; built $(date -u +%Y-%m-%dT%H:%M:%SZ); comparison tools in ${D}"
    echo "kind directory image-name bytes sha256"
    printf '%s' "${ROWS}"
} | tee "${D}/bench_images_r0542.txt"
[ "${FAIL}" -eq 0 ] && echo "BENCH IMAGES OK (written ${D}/bench_images_r0542.txt)" || echo "BENCH IMAGES: A CHECK FAILED"
exit "${FAIL}"
