#!/usr/bin/env bash
#
# build_diag_images.sh - R0546 Gate 4 finding B1-HANG (docs/gate4_finding_b1_hang.md), OPTION A, chosen by Francesco 2026-10-16 ("1", read as
# option A, the first option of section 8): THE THREE DIAGNOSTIC KERNELS of the bisection, State of the Art only, from a COMMITTED CLEAN TREE
# (`git clone` at the commit, outside every work tree, never written to) in FRESH, NAMED build directories (ADR-0082 D2's cache trap). Each is the F
# kernel's recipe (build_flip_images.sh, arm F) with exactly one more thing changed than the one before; names of equal length (R0539's rule, the
# 13 characters of r0546-bench-f):
#     D1  r0546-diag-d1  F + -DAMINDS_FLIP_DIAG=D1: H_guard 12,000 us (M's) in place of A-1's 1,000 us; cut 1, phi -4,907, O2, N 5, n_1 100, L_late    build-r0546-diag-d1
#     D2  r0546-diag-d2  F + -DAMINDS_FLIP_DIAG=D2: D1 and phi 0 (M's) in place of A-1's -4,907 us                                                 build-r0546-diag-d2
#     D3  r0546-diag-d3  D2 with -DAMINDS_FLIP_CUT=OFF: the cut off                                                                                build-r0546-diag-d3
#   [the bisection's second round, 2026-10-17 (D2 stops, D3 runs: the cut implicated; docs/gate4_finding_b1_hang.md Addendum 1, docs/gate4_diag2_kernels.md):]
#     D4  r0546-diag-d4  F + -DAMINDS_FLIP_DIAG=D4: D2 and a per-field trace of core 0's cut path on the console from field 3,700                   build-r0546-diag-d4
#     D5  r0546-diag-d5  F + -DAMINDS_FLIP_DIAG=D5: D2 with ks_cut called directly by fb_on_frame, not through the hook                           build-r0546-diag-d5
#   D1-D3 are built again exactly as before, so their rows must reproduce the table committed at eb88800e (the committed copy is checked here).
#   AMINDS_FLIP_DIAG is the cores default's sixteenth deny term, so every recipe here types -DAMINDS_SMP_CORES=ON (the value F computes).
#   Checks, each a PASS/FAIL line: the machine diff against R0546's base is EMPTY and the src/hal files changed are in declared_hal_files_r0546.txt;
#   per kernel the configure witnesses ("R0546 flip: ON, cut: <cut>, cal: OFF", "R0542 cores: ON", "R0546 flip diag: <D>"), the banner tokens present
#   and absent, the name and disk=, the build under -Wall -Wextra -Werror, tools/check_rpi4_boot_image.sh, tests/check_flip_worker.sh (F1-F10) and
#   its --selftest, tests/check_den_worker.sh kind C (W9) and its --selftest, tests/check_cores_board_structure.sh and its --selftest; and the
#   numbers the kernel hands core 2, read back from the linked ELF against the F kernel's disassembly (H_guard 12,000 materialised; phi -4,907's
#   immediates present in D1, absent in D2-D5) - so a kernel that does not carry its override fails here, not on the board; the trace and the call
#   read back from the linked image (D4: the "[R0546 TR]" text, fb_on_frame loading the hook word and calling through a register; D5: no "[R0546 TR]",
#   fb_on_frame with no register branch and no load of the hook word; D1-D3: no "[R0546 TR]"); and D1-D3's rows against the committed table's
#   (diag_images_r0546.txt, D1-D3 as built from eb88800e). Sizes and sha256 go to <out-dir>/build-r0546-tables/diag_images_r0546.txt (copy committed as
#   tests/target/diag_images_r0546.txt for the run sheet).
# These are DIAGNOSTIC kernels, not product images: outside ADR-0084's numbers by design, nothing is judged on them (docs/gate4_diag_kernels.md).
# The Kickstart ROM is read in place by CMake (never copied); the diskette is a NAME in the image (no ADF is read here).
# Usage:  bash build_diag_images.sh <commit> [out-dir]      (out-dir defaults to the repository root, where build-*/ is ignored); exit non-zero on a FAIL
#         BENCH_TMP: the scratch parent (must be outside every work tree).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_diag_images.sh <commit> [out-dir]}"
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
X="$(mktemp -d "${BENCH_TMP:-${TMPDIR:-/tmp}}/r0546_diag.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${T}" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone at ${CC} is not clean"; exit 2; }
echo "=== R0546 build_diag_images.sh: the diagnostic kernels D1-D5 (finding B1-HANG, option A) from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
if [ -z "$(git -C "${T}" diff "${BASE}" "${CC}" -- src/machine include reference third_party tools)" ]; then echo "  [PASS] the machine diff: git diff ${BASE} ${CC:0:12} -- src/machine include reference third_party tools is empty"
else echo "  [FAIL] the machine diff is not empty"; FAIL=1; fi
DECL="${T}/releases/R0546_Flip_Core/tests/target/declared_hal_files_r0546.txt"
OUTSIDE="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | grep -vxF -f <(grep -v '^#' "${DECL}" | sed '/^$/d'))"
if [ -z "${OUTSIDE}" ]; then echo "  [PASS] the src/hal files changed since ${BASE} are all in the declared list"; else echo "  [FAIL] src/hal files changed outside the declared list: ${OUTSIDE}"; FAIL=1; fi
NM="${TCBIN}/aarch64-none-elf-nm"; OD="${TCBIN}/aarch64-none-elf-objdump"
ROWS=""
for spec in "d1|D1|ON|12000|-4907" "d2|D2|ON|12000|0" "d3|D2|OFF|12000|0" "d4|D4|ON|12000|0" "d5|D5|ON|12000|0"; do
    IFS='|' read -r k dg cut hg phi <<< "${spec}"
    dd="build-r0546-diag-${k}"; n="r0546-diag-${k}"; D="${OUT}/${dd}"; img="${D}/kernel8.img"; elf="${D}/aminds_rpi4_boot.elf"
    rm -rf "${D}"
    if ! cmake -B "${D}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" \
         "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON "-DAMINDS_FLIP_CUT=${cut}" \
         -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "-DAMINDS_FLIP_DIAG=${dg}" > "${D}.cfg.log" 2>&1; then
        echo "  [FAIL] ${k}: configure: $(grep -m1 -A1 'CMake Error' "${D}.cfg.log" | tail -1)"; FAIL=1; continue; fi
    if ! cmake --build "${D}" -j4 > "${D}.build.log" 2>&1; then echo "  [FAIL] ${k}: build (under -Wall -Wextra -Werror): $(grep -m1 error "${D}.build.log")"; FAIL=1; continue; fi
    ok=1; why=""
    for w in "R0546 flip: ON, cut: ${cut}, cal: OFF" "R0542 cores: ON" "R0546 flip diag: ${dg}"; do grep -qF -- "${w}" "${D}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qE -- '-W(all|extra)' "${D}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" && grep -q -- '-Werror' "${D}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" || { ok=0; why="${why} [flags lack -Wall -Wextra -Werror]"; }
    pres="smp=on smp-cores=on flip-core=on flip-diag=${dg}"; abs="flip-cal=on cores-k=on cores-fw=on board-hash=on cores-depth="
    if [ "${cut}" = ON ]; then pres="${pres} flip-cut=on"; else abs="${abs} flip-cut=on"; fi
    for t in ${pres}; do grep -qa -- " ${t}" "${img}" || { ok=0; why="${why} [banner lacks ${t}]"; }; done
    for t in ${abs}; do grep -qa -- " ${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }; done
    grep -qaF "disk=${SOTA}" "${img}" || { ok=0; why="${why} [banner lacks disk=]"; }
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [the image lacks its name]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure 'R0546 flip: ON, cut: ${cut}, cal: OFF', 'R0542 cores: ON', 'R0546 flip diag: ${dg}'; banner holds ${pres// /, }; none of ${abs// /, }; disk=${SOTA}; name ${n}; built under -Wall -Wextra -Werror" \
                      || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    # the numbers core 2 is handed (fc_start's stores of ctl.phase_us and ctl.h_guard_us), as a DIFFERENTIAL witness against the F kernel's own
    # disassembly (build-r0546-f-sota at 14cceab0): F materialises no mov/movk/movn of 0x2ee0 (12,000), and holds 0x132b (4,907, put_signed's
    # magnitude) and 0xecd5 (the upper half of -4,907, packed into fc_start's 64-bit store of ctl). So H_guard 12,000 needs a materialised 0x2ee0;
    # phi -4,907 needs 0x132b or 0xecd5; phi 0 needs neither.
    "${OD}" -d --no-show-raw-insn "${elf}" > "${X}/dis" 2>/dev/null
    python3 -I -B - "${X}/dis" "${hg}" "${phi}" > "${X}/nums" 2>&1 <<'PY'
import re, sys
dis, hg, phi = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
txt = open(dis, encoding="utf-8", errors="replace").read()
def n(h): return len(re.findall(r"\bmov[kn]?\s+[wx]\d+, #0x%s\b" % h, txt))
a, b, c = n("2ee0"), n("132b"), n("ecd5")
ok_hg = (a > 0) if hg == 12000 else (a == 0)
ok_phi = (b + c > 0) if phi == -4907 else (b + c == 0)
print("H_guard %d: 0x2ee0 materialised %d time(s) (%s); phi %d: 0x132b %d, 0xecd5 %d time(s) (%s)" % (hg, a, "as required" if ok_hg else "NOT as required", phi, b, c, "as required" if ok_phi else "NOT as required"))
sys.exit(0 if (ok_hg and ok_phi) else 1)
PY
    if [ $? -eq 0 ]; then echo "  [PASS] ${k}: the numbers core 2 is handed, read from the linked image against F's disassembly - $(cat "${X}/nums")"
    else echo "  [FAIL] ${k}: $(cat "${X}/nums")"; FAIL=1; fi
    # the trace and the call (the second round): D4's trace text and its call through the hook; D5's direct call; no trace text in D1-D3
    ntr=$(grep -ac '\[R0546 TR\]' "${img}"); FOF="$(awk '/<fb_on_frame>:/,/^$/' "${X}/dis")"
    nrb=$(printf '%s\n' "${FOF}" | grep -cE '[[:space:]](blr|br)[[:space:]]+x[0-9]+'); nhk=$(printf '%s\n' "${FOF}" | grep -cE '#208\]')
    case "${dg}" in
        D4) [ "${ntr}" -gt 0 ] && [ "${nhk}" -ge 1 ] && [ "${nrb}" -ge 1 ]; tw=$?;;
        D5) [ "${ntr}" -eq 0 ] && [ "${nhk}" -eq 0 ] && [ "${nrb}" -eq 0 ]; tw=$?;;
        *)  [ "${ntr}" -eq 0 ]; tw=$?;;
    esac
    if [ -n "${FOF}" ] && [ "${tw}" -eq 0 ]; then echo "  [PASS] ${k}: the trace and the call read back - '[R0546 TR]' in the image ${ntr} time(s); fb_on_frame: ${nhk} load(s) of the hook word (+208), ${nrb} register branch(es)"
    else echo "  [FAIL] ${k}: the trace and the call - '[R0546 TR]' ${ntr}, fb_on_frame hook loads ${nhk}, register branches ${nrb} (fb_on_frame $([ -n "${FOF}" ] && echo found || echo 'NOT found'))"; FAIL=1; fi
    # the scans of every cores flip image (build_flip_images.sh's, unchanged)
    if RPI4_NM="${NM}" RPI4_OBJDUMP="${OD}" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${D}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${D}.bi.log"; then
        echo "  [PASS] ${k}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${D}.bi.log") PASS; $(grep -o '\.bss is [0-9]* bytes (g_machine [0-9]*; bound \[[0-9]*, [0-9]*)' "${D}.bi.log" | head -1))"
    else echo "  [FAIL] ${k}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${D}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" "${elf}" > "${D}.fscan.log" 2>&1; then echo "  [PASS] ${k}: check_flip_worker.sh F1-F10 ($(grep -o 'static chain from smp_flip_worker_main is [0-9]* bytes' "${D}.fscan.log"); census: $(grep -o 'census (image kind [a-z]*): .*' "${D}.fscan.log" | cut -c1-90))"
    else echo "  [FAIL] ${k}: check_flip_worker.sh: $(grep '\[FAIL\]' "${D}.fscan.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" --selftest "${elf}" > "${D}.fscanst.log" 2>&1; then echo "  [PASS] ${k}: check_flip_worker.sh --selftest ($(grep -c 'selftest: mutant' "${D}.fscanst.log") mutants, each failing its rule alone; the identity case passes)"
    else echo "  [FAIL] ${k}: check_flip_worker.sh --selftest: $(grep '\[FAIL\]' "${D}.fscanst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" "${elf}" C > "${D}.w9.log" 2>&1; then echo "  [PASS] ${k}: check_den_worker.sh (kind C), unchanged ($(grep -c '\[PASS\] W9-' "${D}.w9.log") rules)"
    else echo "  [FAIL] ${k}: check_den_worker.sh: $(grep '\[FAIL\]' "${D}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" C > "${D}.w9st.log" 2>&1; then echo "  [PASS] ${k}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${D}.w9st.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] ${k}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${D}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" "${elf}" > "${D}.cbs.log" 2>&1; then echo "  [PASS] ${k}: check_cores_board_structure.sh ($(grep -c '\[PASS\] S' "${D}.cbs.log") rules)"
    else echo "  [FAIL] ${k}: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${D}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${D}.cbsst.log" 2>&1; then echo "  [PASS] ${k}: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${D}.cbsst.log") mutants killed)"
    else echo "  [FAIL] ${k}: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${D}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    ROWS="${ROWS}${k^^} ${dd} ${n} \"${SOTA}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) $(stat -c %s "${elf}") $(sha256sum "${elf}" | cut -d' ' -f1)
"
done
{
    echo "# R0546 diagnostic kernels (finding B1-HANG, option A; NOT product images) from ${CC}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "# kernel directory image-name disk kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
    printf '%s' "${ROWS}"
} > "${X}/tab"
mkdir -p "${OUT}/build-r0546-tables"; cp "${X}/tab" "${OUT}/build-r0546-tables/diag_images_r0546.txt"
# D1-D3 against the committed table's rows (as built from eb88800e): the same sizes and sha256, kernel8.img and ELF
COMMITTED="${T}/releases/R0546_Flip_Core/tests/target/diag_images_r0546.txt"
for k in D1 D2 D3; do
    a="$(grep "^${k} " "${COMMITTED}" | cut -d'"' -f3)"; b="$(grep "^${k} " "${X}/tab" | cut -d'"' -f3)"
    if [ -n "${a}" ] && [ "${a}" = "${b}" ]; then echo "  [PASS] ${k}: sizes and sha256 equal to the committed table's row (${b:1:80}...)"
    else echo "  [FAIL] ${k}: the row differs from the committed table's (committed '${a}', built '${b}')"; FAIL=1; fi
done
echo "--- the kernels (also in ${OUT}/build-r0546-tables/diag_images_r0546.txt)"; sed 's/^/  /' "${X}/tab"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL CHECKS PASS' || echo 'FAILURES above') ==="
exit "${FAIL}"
