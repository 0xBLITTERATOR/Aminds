#!/usr/bin/env bash
#
# R0541 (specs/denise_core1_host.md 7.1 and 7.2 (c); ADR-0080 D1.4 and D2.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a
# tutti i gruppi.") - THE DEFAULT BOARD IMAGES ARE BYTE-IDENTICAL TO THE BASE'S. R0539's method (its offbuild_identity.sh): every tree is
# extracted OUTSIDE any repository, so the board-hash image's build identity reads "unknown-dirty" in both (two git extracts agree; two
# commits would differ by design), every configuration is built with the same AMINDS_IMAGE_NAME, and kernel8.img AND the ELF are compared.
#
#   plain      no ROM                                                (the default: AMINDS_SMP ON since R0539)
#   ks         -DAMINDS_KICKSTART_ROM=<rom>                          (the default Kickstart image)
#   hash       -DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON + ROM         (R0539: the hash image is built with the substrate OFF)
#   probe      -DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON          (R0539: likewise)
#   off-plain  -DAMINDS_SMP=OFF                                      (the pre-flip plain image)
#   off-ks     -DAMINDS_SMP=OFF + ROM
#   k-bar      -DAMINDS_SMP_BARRIER=ON + ROM                         (R0536's research image: E-LPROF's deletion edits smp_bar.c)
#   k-fault    -DAMINDS_SMP_FAULT_TEST=ON + ROM                      (R0535's research image: E-LPROF's deletion edits smp_rpi4.c)
#
# Modes:
#   record              build the set from the BASE commit (base_commit.txt, d24ccda7, extracted by git archive) and write the sha256 and
#                       size of each kernel8.img and ELF to baseline_hashes.txt. Does not depend on the working tree.
#   check               build the set from an extract of the working tree (tracked + untracked-not-ignored files) and compare with
#                       baseline_hashes.txt. This is spec 7.2 (c): the option AM_CORES is not a board option in R0541 (D15), so every
#                       board image of the release must equal the base's.
#   check-commit <c>    the same, from the commit <c> (git archive): used by elprof_deletion_identity.sh for Gate 3 commit 1.
# Also, in both check modes: the base Kickstart image rebuilt now equals the recorded one (the toolchain and the ROM are the baseline's).
#
# The Kickstart ROM is REQUIRED and read in place (never copied into the tree): a missing ROM FAILS the script, it does not skip.
# Needs the Arm toolchain (aarch64-none-elf-gcc). Every tree and build directory is under a mktemp directory in ${TMPDIR:-/tmp}.
# Usage: bash offbuild_identity.sh record|check|check-commit <commit> [repo-root]
set -u
MODE="${1:-check}"
COMMIT=""
if [ "${MODE}" = check-commit ]; then COMMIT="${2:-}"; shift; [ -n "${COMMIT}" ] || { echo "usage: $0 check-commit <commit> [repo-root]"; exit 2; }; fi
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASEF="${HERE}/baseline_hashes.txt"
BASEC="$(cat "${HERE}/base_commit.txt")"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
case "${MODE}" in record|check|check-commit) ;; *) echo "usage: $0 record|check|check-commit <commit> [repo-root]"; exit 2;; esac
X="$(mktemp -d "${TMPDIR:-/tmp}/r0541_ident.XXXXXX")"        # outside every repository
trap 'rm -rf "${X}"' EXIT
DIRS="src include third_party tools firmware reference"
NAME=r0541-identity
CONFIGS="plain ks hash probe off-plain off-ks k-bar k-fault"

extract_commit() {   # extract_commit <commit> <dir>
    mkdir -p "$2"
    git -C "${ROOT}" archive "$1" -- ${DIRS} | tar -x -C "$2"
}
extract_tree() {     # the working tree: tracked and untracked-not-ignored files
    mkdir -p "$1"
    ( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard -- ${DIRS} | tar --null -T - -c ) | tar -x -C "$1"
}
args_of() {          # args_of <config>
    case "$1" in
        plain)     echo "" ;;
        ks)        echo "-DAMINDS_SMP_CORES=OFF -DAMINDS_KICKSTART_ROM=${ROM}" ;;   # [Amended by ADR-0082 (R0543) D11, RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."): the default Kickstart image is image C; the pre-flip image is typed; the baseline file is not edited]
        hash)      echo "-DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        probe)     echo "-DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON" ;;
        off-plain) echo "-DAMINDS_SMP=OFF" ;;
        off-ks)    echo "-DAMINDS_SMP=OFF -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        k-bar)     echo "-DAMINDS_SMP_BARRIER=ON -DAMINDS_KICKSTART_ROM=${ROM}" ;;
        k-fault)   echo "-DAMINDS_SMP_FAULT_TEST=ON -DAMINDS_KICKSTART_ROM=${ROM}" ;;
    esac
}
build() {            # build <tree> <dir> <config>
    local t="$1" d="$2" c="$3"
    rm -rf "${d}"
    # shellcheck disable=SC2046
    cmake -B "${d}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" \
          -DAMINDS_IMAGE_NAME="${NAME}" $(args_of "${c}") > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${c}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${c}"; tail -5 "${d}.build.log"; exit 2; }
}
hashes() {           # hashes <label> <dir>
    echo "$1 kernel8.img $(sha256sum "$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "$2/kernel8.img")"
    echo "$1 aminds_rpi4_boot.elf $(sha256sum "$2/aminds_rpi4_boot.elf" | cut -d' ' -f1) $(stat -c %s "$2/aminds_rpi4_boot.elf")"
}
table() {            # table <tree> <tag>
    local c
    for c in ${CONFIGS}; do build "$1" "${X}/b-$2-${c}" "${c}"; hashes "${c}" "${X}/b-$2-${c}"; done
}
echo "=== R0541 7.1/7.2 (c): the board images against the base ${BASEC:0:8} (mode ${MODE}${COMMIT:+ ${COMMIT}}) ==="
echo "ROM sha256 $(sha256sum "${ROM}" | cut -c1-16)... (read in place); $(aarch64-none-elf-gcc --version | head -1)"
extract_commit "${BASEC}" "${X}/base"
if [ "${MODE}" = record ]; then
    table "${X}/base" base | tee "${BASEF}"
    echo "recorded ${BASEF} (base ${BASEC}, extracted by git archive)"
    exit 0
fi
[ -f "${BASEF}" ] || { echo "[FAIL] ${BASEF} missing"; exit 2; }
if [ "${MODE}" = check-commit ]; then extract_commit "${COMMIT}" "${X}/new"; else extract_tree "${X}/new"; fi
NOW="$(table "${X}/new" new)"
echo "${NOW}"
if [ "${NOW}" = "$(cat "${BASEF}")" ]; then
    echo "  [PASS] all $(echo "${NOW}" | wc -l) hashes (${CONFIGS}; kernel8.img and the ELF) equal baseline_hashes.txt (cmp-equivalent: sha256 and size)"
else
    echo "  [FAIL] the images differ from the recorded baseline:"
    diff <(cat "${BASEF}") <(printf '%s\n' "${NOW}") | sed 's/^/    /'
    FAIL=1
fi
for c in ${CONFIGS}; do   # a literal cmp as well, against the base rebuilt now, for the four the task names
    case "${c}" in plain|ks|hash|probe) ;; *) continue;; esac
    build "${X}/base" "${X}/b-base-${c}" "${c}"
    for f in kernel8.img aminds_rpi4_boot.elf; do
        if cmp -s "${X}/b-base-${c}/${f}" "${X}/b-new-${c}/${f}"; then echo "  [PASS] cmp ${c}/${f}: identical to the base rebuilt now"
        else echo "  [FAIL] cmp ${c}/${f}: differs from the base rebuilt now"; FAIL=1; fi
    done
done
if [ "$(hashes ks "${X}/b-base-ks")" = "$(grep '^ks ' "${BASEF}")" ]; then echo "  [PASS] the base Kickstart image rebuilt now equals the recorded one (the toolchain and the ROM are the baseline's)"
else echo "  [FAIL] the base Kickstart image rebuilt now differs from the recorded baseline (a toolchain change?)"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] && echo "IDENTITY OK" || echo "IDENTITY FAILED"
exit "${FAIL}"
