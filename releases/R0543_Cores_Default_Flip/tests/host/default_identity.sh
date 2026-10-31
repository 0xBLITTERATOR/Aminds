#!/usr/bin/env bash
# R0543 (ADR-0082 D11, SPEC 6) - THE DEFAULT-IMAGE IDENTITY PROOFS. R0541's method (releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh):
# every tree is extracted OUTSIDE any repository (git archive of a commit; the working tree by git ls-files), the image name is r0541-identity
# (the name R0541's baseline was recorded with: the name is a string in the image), the Kickstart ROM is read in place and REQUIRED (missing = FAIL,
# not SKIP), kernel8.img and the ELF are compared by sha256 and size and, where the spec says so, by cmp.
#
#   rows (new tree = the working tree, or the commit given; base tree = base_commit.txt, the commit r0543-gate3 was cut from):
#     seven   plain hash probe off-plain off-ks k-bar k-fault, args as R0541's args_of      -> EQUAL to R0541's baseline_hashes.txt AND cmp-identical to the base commit's own build
#             of the same configuration (DI_NO_BASE_CMP=1 skips the second, for the mutation runner)
#     ks-default      the ROM alone (the computed default = image C)                          -> DIFFERS from the baseline ks
#     ks-explicit-ON  the ROM and -DAMINDS_SMP_CORES=ON                                       -> cmp-equal to ks-default (kernel8.img and ELF)
#     ks-off          the ROM and -DAMINDS_SMP_CORES=OFF                                      -> EQUAL to the baseline ks (913,140 bytes)
#     base-ks         the base tree's default Kickstart image, built now                      -> cmp-equal to ks-off (the pre-flip image is one flag)
#     base-ks-ON      the base tree with -DAMINDS_SMP_CORES=ON                                -> cmp-equal to ks-default (C is what R0542 built as C)
#   The R0541 baseline file is not edited (it is R0541's, frozen).
#   [Amended by R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.3, sitting (b2) read row 10, PASS, 2026-10-31): the computed default of the Kickstart
#   image is now the flip image (AMINDS_FLIP_CORE and AMINDS_FLIP_CUT ON). D16.3 names three rows of this table whose meaning changes - ks-default
#   ("the computed default = image C"), ks-explicit-ON and base-ks-ON ("C is what R0542 built as C") - and its rule, "a recipe that means image C
#   types -DAMINDS_FLIP_CORE=OFF": the four ks rows that mean image C (ks-default, ks-explicit-ON, and on the base tree base-ks-ON, which shares
#   their arguments) type it, and every relation of the table holds as written, for image C. The base tree does not know the option (CMake notes an
#   unused variable). The flip image itself is proved by R0546's build_flip_images.sh (the default Kickstart image = the sat F image).]
# Environment (for the mutation runner, which proves the rows fail when they should): DI_ROWS="a b ..." restricts the rows (ks-default ks-explicit-ON
#   ks-off base-ks base-ks-ON and the seven names; default all); DI_BASELINE=<file> overrides the baseline file; DI_REPO=<root> the repository.
# Usage: bash default_identity.sh [check | check-commit <commit>]
set -u
MODE="${1:-check}"; COMMIT=""
if [ "${MODE}" = check-commit ]; then COMMIT="${2:-}"; [ -n "${COMMIT}" ] || { echo "usage: $0 [check | check-commit <commit>]"; exit 2; }; fi
case "${MODE}" in check|check-commit) ;; *) echo "usage: $0 [check | check-commit <commit>]"; exit 2;; esac
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${DI_REPO:-$(cd "${HERE}/../../../.." && pwd)}"
BASEF="${DI_BASELINE:-${ROOT}/releases/R0541_Denise_Core1/tests/host/baseline_hashes.txt}"
BASEC="$(cat "${HERE}/base_commit.txt")"
ROWS="${DI_ROWS:-plain hash probe off-plain off-ks k-bar k-fault ks-default ks-explicit-ON ks-off base-ks base-ks-ON}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
[ -f "${BASEF}" ] || { echo "[FAIL] ${BASEF} missing"; exit 2; }
X="$(mktemp -d "${DI_TMP:-${TMPDIR:-/tmp}}/r0543_ident.XXXXXX")"        # outside every repository
trap 'rm -rf "${X}"' EXIT
DIRS="src include third_party tools firmware reference"
NAME=r0541-identity
want() { case " ${ROWS} " in *" $1 "*) return 0;; *) return 1;; esac; }
extract_commit() { mkdir -p "$2"; git -C "${ROOT}" archive "$1" -- ${DIRS} | tar -x -C "$2"; }
extract_tree()   { mkdir -p "$1"; ( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard -- ${DIRS} | tar --null -T - -c ) | tar -x -C "$1"; }
args_of() {          # R0541's args_of, for the seven; the ks rows are this script's
    case "$1" in
        plain)          echo "" ;;
        hash)           echo "-DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        probe)          echo "-DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON" ;;
        off-plain)      echo "-DAMINDS_SMP=OFF" ;;
        off-ks)         echo "-DAMINDS_SMP=OFF -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        k-bar)          echo "-DAMINDS_SMP_BARRIER=ON -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        k-fault)        echo "-DAMINDS_SMP_FAULT_TEST=ON -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        base-ks)        echo "-DAMINDS_KICKSTART_ROM=${ROM}" ;;
        ks-default)     echo "-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=OFF" ;;   # [R0546 Gate 5, D16.3: image C types the flip core off]
        ks-explicit-ON|base-ks-ON)   echo "-DAMINDS_SMP_CORES=ON -DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=OFF" ;;   # [R0546 Gate 5, D16.3]
        ks-off)         echo "-DAMINDS_SMP_CORES=OFF -DAMINDS_KICKSTART_ROM=${ROM}" ;;
    esac
}
build() {            # build <tree> <dir> <row>
    local t="$1" d="$2" c="$3"
    rm -rf "${d}"
    # shellcheck disable=SC2046
    cmake -B "${d}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" \
          -DAMINDS_IMAGE_NAME="${NAME}" $(args_of "${c}") > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${c}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${c}"; tail -5 "${d}.build.log"; exit 2; }
}
hl() { echo "$1 $2 $(sha256sum "$3/$2" | cut -d' ' -f1) $(stat -c %s "$3/$2")"; }
hashes() { hl "$1" kernel8.img "$2"; hl "$1" aminds_rpi4_boot.elf "$2"; }
cmp2() {             # cmp2 <label> <dirA> <dirB>: kernel8.img and the ELF cmp-identical
    local f ok=1
    for f in kernel8.img aminds_rpi4_boot.elf; do cmp -s "$2/${f}" "$3/${f}" || ok=0; done
    if [ "${ok}" = 1 ]; then echo "  [PASS] $1: kernel8.img ($(stat -c %s "$2/kernel8.img") bytes, sha256 $(sha256sum "$2/kernel8.img" | cut -c1-16)...) and the ELF are cmp-identical"
    else echo "  [FAIL] $1: the images differ"; FAIL=1; fi
}
echo "=== R0543 SPEC 6: the default-image identity proofs, against the base ${BASEC:0:8} (mode ${MODE}${COMMIT:+ ${COMMIT}}; rows: ${ROWS}) ==="
echo "ROM sha256 $(sha256sum "${ROM}" | cut -c1-16)... (read in place); $(aarch64-none-elf-gcc --version | head -1)"
if [ "${MODE}" = check-commit ]; then extract_commit "${COMMIT}" "${X}/new"; else extract_tree "${X}/new"; fi
extract_commit "${BASEC}" "${X}/base"
for c in ${ROWS}; do
    case "${c}" in base-ks|base-ks-ON) build "${X}/base" "${X}/b-${c}" "${c}";; *) build "${X}/new" "${X}/b-${c}" "${c}";; esac
done
for c in plain hash probe off-plain off-ks k-bar k-fault; do
    want "${c}" || continue
    if [ "$(hashes "${c}" "${X}/b-${c}")" = "$(grep "^${c} " "${BASEF}")" ]; then
        echo "  [PASS] ${c}: kernel8.img ($(stat -c %s "${X}/b-${c}/kernel8.img") bytes) and the ELF equal R0541's recorded baseline (sha256 and size)"
    else echo "  [FAIL] ${c}: differs from R0541's recorded baseline"; diff <(grep "^${c} " "${BASEF}") <(hashes "${c}" "${X}/b-${c}") | sed 's/^/    /'; FAIL=1; fi
done
for c in plain hash probe off-plain off-ks k-bar k-fault; do   # and byte for byte against the base commit's own build of the same configuration (main before the flip)
    want "${c}" || continue
    [ "${DI_NO_BASE_CMP:-0}" = 1 ] && continue
    build "${X}/base" "${X}/b-base7-${c}" "${c}"
    cmp2 "${c}: the new tree == main at ${BASEC:0:8} (same configuration, built now)" "${X}/b-base7-${c}" "${X}/b-${c}"
done
if want ks-default; then
    if ! [ "$(hl ks kernel8.img "${X}/b-ks-default")" = "$(grep '^ks kernel8.img' "${BASEF}")" ]; then
        echo "  [PASS] ks-default (the computed default = image C) DIFFERS from the baseline ks ($(stat -c %s "${X}/b-ks-default/kernel8.img") bytes against $(grep '^ks kernel8.img' "${BASEF}" | cut -d' ' -f4))"
    else echo "  [FAIL] ks-default equals the baseline ks: the default did not flip"; FAIL=1; fi
fi
want ks-default && want ks-explicit-ON && cmp2 "ks-default == ks-explicit-ON (the shipped configuration is -DAMINDS_SMP_CORES=ON)" "${X}/b-ks-default" "${X}/b-ks-explicit-ON"
if want ks-off; then
    if [ "$(hashes ks "${X}/b-ks-off")" = "$(grep '^ks ' "${BASEF}")" ]; then
        echo "  [PASS] ks-off (-DAMINDS_SMP_CORES=OFF): kernel8.img ($(stat -c %s "${X}/b-ks-off/kernel8.img") bytes) and the ELF equal R0541's recorded baseline ks"
    else echo "  [FAIL] ks-off differs from R0541's recorded baseline ks"; diff <(grep '^ks ' "${BASEF}") <(hashes ks "${X}/b-ks-off") | sed 's/^/    /'; FAIL=1; fi
fi
want ks-off && want base-ks && cmp2 "base-ks == ks-off (the pre-flip image is reproducible with one flag)" "${X}/b-base-ks" "${X}/b-ks-off"
want ks-default && want base-ks-ON && cmp2 "base-ks-ON == ks-default (C is what R0542 built as C)" "${X}/b-base-ks-ON" "${X}/b-ks-default"
[ "${FAIL}" -eq 0 ] && echo "IDENTITY OK" || echo "IDENTITY FAILED"
exit "${FAIL}"
