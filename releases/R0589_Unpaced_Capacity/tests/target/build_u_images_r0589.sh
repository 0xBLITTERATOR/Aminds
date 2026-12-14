#!/usr/bin/env bash
#
# build_u_images_r0589.sh - R0589 (ADR-0095 D1, D5, D6, RATIFIED by Francesco 2026-12-14; specs/unpaced_capacity.md revision 2, AU-4, AU-9; his ratification: "R0590's sitting will have
# three U runs - State of the Art 270 s, Capricorn One 205 s, Workbench 1.3 200 s - built at R0590's commit after R0591"). Model in force: Opus 5.5.
# THE THREE UNPACED IMAGES AT A GIVEN COMMIT, for R0590 to call at its own commit (AU-9: the U images at the SAME commit as R0590's F and H images). It does not deliver: nothing is
# written to /home/francesco/aminds-target-images (refused as an out-dir); delivery, the folder per kernel and its config.txt are the sitting's (R0590's) step, and the board is Francesco's.
#   (1) the commit's STATE_OF_THE_ART_MILESTONE_STATE.md "What ships" line must carry the shipped sha256 given (F5: read from the state file at the time, no fixed file named here);
#   (2) the shipped recipe is built at the commit under the shipped build name and must reproduce that sha256 (the U images are that configuration plus the option: AU-2's premise);
#   (3) r<prefix>-u-sota, r<prefix>-u-capricorn, r<prefix>-u-wb13: -DAMINDS_UNPACED=ON, each title's diskette, the shipped recipe otherwise; for each: the configure witness
#       "R0589 unpaced: ON", the banner = the shipped build's banner with the U name, ' unpaced=on' after 'flip-cut=on' and the title's diskette (AU-4); the delivery guard REFUSES it
#       (check_not_shipped_r0589.sh exit 1: it can never go out as shipped); AT-2 against the shipped build (check_elf_r0589.py); tools/check_rpi4_boot_image.sh at the commit (AT-7)
#   (4) <out-dir>/<name>/kernel8-<name>.img and aminds_rpi4_boot.elf, SHA256SUMS, and <out-dir>/u_images_record.txt
# Usage: bash build_u_images_r0589.sh <commit> <out-dir> <shipped-build-name> <shipped-sha256> [--prefix r0590]      (R0589_J = make jobs, default 3)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
usage() { echo "usage: build_u_images_r0589.sh <commit> <out-dir> <shipped-build-name> <shipped-sha256> [--prefix r0590]"; exit 2; }
[ $# -ge 4 ] || usage
C="$(git -C "${REPO}" rev-parse --verify "$1^{commit}")" || usage
mkdir -p "$2"; OUT="$(cd "$2" && pwd)"
SNAME="$3"; SSHA="$4"; shift 4
PFX=r0590; [ "${1:-}" = --prefix ] && { PFX="${2:?usage}"; shift 2; }
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory (this script does not deliver)"; exit 2;; esac
echo "${SSHA}" | grep -qE '^[0-9a-f]{64}$' || { echo "[FAIL] the shipped sha256 is not 64 hex digits"; exit 2; }
echo "${PFX}" | grep -qE '^r[0-9]{4}$' || { echo "[FAIL] the prefix must be r<4 digits> (the name rule of ADR-0095 D1)"; exit 2; }
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
J="${R0589_J:-3}"
W="${TMPDIR:-/tmp}/r0589-uimages"; T="${W}/t"
TITLES="sota capricorn wb13"
disk() { case "$1" in sota) echo "State of the Art (Spaceballs).adf";; capricorn) echo "Capricorn One (Cydonia).adf";; wb13) echo "Wb13_1.adf";; esac; }
FAIL=0
exec > >(tee "${OUT}/u_images_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
clean() {   # only this script's own scratch, by name
    local n
    case "${W}" in */r0589-uimages) ;; *) return 0;; esac
    [ -e "${T}" ] && rm -r -- "${T}"
    for n in ship ${TITLES}; do [ -e "${W}/build-${n}" ] && rm -r -- "${W}/build-${n}"; done
    return 0
}
trap clean EXIT
echo "=== build_u_images_r0589.sh: commit ${C:0:12}; shipped build ${SNAME}, sha256 ${SSHA}; U names ${PFX}-u-<title>; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1); cmake: $(cmake --version | head -1)"
# (1)
SHIP_LINE="$(git -C "${REPO}" show "${C}:STATE_OF_THE_ART_MILESTONE_STATE.md" 2>/dev/null | grep -m1 '^- \*\*What ships\.\*\*')"
echo "${SHIP_LINE}" | grep -qF "${SSHA}" && pass "(1) the commit's state file 'What ships' carries ${SSHA:0:16}... ($(echo "${SHIP_LINE}" | grep -oE 'kernel8-r[0-9]{4}-shipped\.img' | head -1))" \
    || { fail "(1) the commit's state file 'What ships' line does not carry ${SSHA}: not the shipped image of this commit"; echo "build_u_images_r0589: FAIL"; exit 1; }
clean; mkdir -p "${T}"
git -C "${REPO}" archive "${C}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${C}"; exit 2; }
grep -q "^option(AMINDS_UNPACED " "${T}/src/hal/rpi4/CMakeLists.txt" || { fail "the commit has no AMINDS_UNPACED option (R0589 is not in it)"; echo "build_u_images_r0589: FAIL"; exit 1; }
bi() {   # bi <label> <cmake args...>
    local n="$1"; shift
    local b="${W}/build-${n}"
    mkdir -p "${OUT}/logs"
    cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_KICKSTART_ROM=${ROM}" "$@" > "${OUT}/logs/${n}.cfg.log" 2>&1 \
        || { fail "${n}: the configure refused ($(grep -A3 'CMake Error' "${OUT}/logs/${n}.cfg.log" | tr '\n' ' ' | grep -oE 'R0[0-9]{3}: [^.]*' | head -1 | cut -c1-160))"; return 1; }
    nice -n 19 cmake --build "${b}" -j"${J}" > "${OUT}/logs/${n}.build.log" 2>&1 || { fail "${n}: the build failed ($(grep -m1 -E 'error|undefined|FAIL' "${OUT}/logs/${n}.build.log" | cut -c1-160))"; return 1; }
    return 0
}
banner() { grep -oaE '=== Aminds IMAGE: [^]]*\]' "$1" | head -1; }
# (2)
if bi ship "-DAMINDS_IMAGE_NAME=${SNAME}" -DAMINDS_DISK_IMAGE=Wb13_1.adf; then
    got="$(sha256sum "${W}/build-ship/kernel8.img" | cut -d' ' -f1)"
    [ "${got}" = "${SSHA}" ] && pass "(2) the shipped recipe at ${C:0:12} as ${SNAME} reproduces ${SSHA:0:16}..." || fail "(2) the shipped recipe gives ${got}, not ${SSHA}: STOP (the U images would not be the shipped configuration plus the option)"
    SBAN="$(banner "${W}/build-ship/kernel8.img")"
    echo "      shipped: ${SBAN}"
fi
# (3) (4)
: > "${OUT}/SHA256SUMS.tmp"
for t in ${TITLES}; do
    n="${PFX}-u-${t}"; dk="$(disk "${t}")"
    bi "${t}" "-DAMINDS_IMAGE_NAME=${n}" "-DAMINDS_DISK_IMAGE=${dk}" -DAMINDS_UNPACED=ON || continue
    b="${W}/build-${t}"
    grep -qF -- "-- R0589 unpaced: ON" "${OUT}/logs/${t}.cfg.log" && pass "(3) ${n}: configure says 'R0589 unpaced: ON'" || fail "(3) ${n}: no ON witness"
    ub="$(banner "${b}/kernel8.img")"
    exp="$(echo "${SBAN:-}" | sed "s/IMAGE: ${SNAME} \[/IMAGE: ${n} [/; s/ flip-cut=on / flip-cut=on unpaced=on /; s/ disk=Wb13_1\.adf\]/ disk=${dk//&/\\&}]/")"
    echo "      ${t}: ${ub}"
    [ -n "${ub}" ] && [ "${ub}" = "${exp}" ] && pass "(3) ${n}: its banner is the shipped one with its name, ' unpaced=on' after 'flip-cut=on' and ${dk} (AU-4)" || fail "(3) ${n}: the banner is not the shipped one plus the token (want: ${exp})"
    bash "${HERE}/check_not_shipped_r0589.sh" "${b}/kernel8.img" > /dev/null; r=$?
    [ "${r}" = 1 ] && pass "(3) ${n}: the delivery guard refuses it (exit 1): it can never go out as shipped" || fail "(3) ${n}: the delivery guard exit ${r}, not 1"
    python3 -I -B "${HERE}/../host/check_elf_r0589.py" --on "${b}/aminds_rpi4_boot.elf" --off "${W}/build-ship/aminds_rpi4_boot.elf" --objdump "${TCBIN}/aarch64-none-elf-objdump" > "${OUT}/logs/${t}.elf_at2.txt" 2>&1 \
        && pass "(3) ${n}: AT-2 against the shipped build (the wait's compare gone, the drain kept)" || fail "(3) ${n}: AT-2 (${OUT}/logs/${t}.elf_at2.txt)"
    # AT-2b's list in full (spec AT-2b: any machine function that differs is reported, not failed, and stated in R0590's reading).
    grep '^AT-2b' "${OUT}/logs/${t}.elf_at2.txt" | sed 's/^/      /'
    RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" \
        bash "${T}/tools/check_rpi4_boot_image.sh" "${b}/aminds_rpi4_boot.elf" "${b}/kernel8.img" > "${OUT}/logs/${t}.boot_image.txt" 2>&1 \
        && pass "(3) ${n}: tools/check_rpi4_boot_image.sh at the commit, by the banner's rule (AT-7: $(grep -c '\[PASS\]' "${OUT}/logs/${t}.boot_image.txt") PASS; $(grep -m1 'SIMD rule:' "${OUT}/logs/${t}.boot_image.txt" | sed 's/^ *//' | cut -c1-100))" \
        || fail "(3) ${n}: check_rpi4_boot_image.sh ($(grep -m1 '\[FAIL\]' "${OUT}/logs/${t}.boot_image.txt" | cut -c1-140))"
    mkdir -p "${OUT}/${n}"
    cp "${b}/kernel8.img" "${OUT}/${n}/kernel8-${n}.img"; cp "${b}/aminds_rpi4_boot.elf" "${OUT}/${n}/aminds_rpi4_boot.elf"
    (cd "${OUT}" && sha256sum "${n}/kernel8-${n}.img" >> SHA256SUMS.tmp)
done
mv "${OUT}/SHA256SUMS.tmp" "${OUT}/SHA256SUMS"
echo "  SHA256SUMS:"; sed 's/^/      /' "${OUT}/SHA256SUMS"
echo "  NOT DELIVERED: nothing is copied to /home/francesco/aminds-target-images; the sitting (R0590) delivers, the board is Francesco's."
echo "build_u_images_r0589: $([ "${FAIL}" = 0 ] && echo PASS || echo FAIL)"
exit "${FAIL}"
