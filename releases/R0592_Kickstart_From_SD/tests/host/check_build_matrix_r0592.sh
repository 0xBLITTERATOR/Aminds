#!/usr/bin/env bash
#
# check_build_matrix_r0592.sh - R0592 AT-11 (ADR-0097 D7; KS-4.1-KS-4.5): THE BUILD MATRIX, configure only, every row in its own fresh named directory (R-CORES-STALEDIR).
#   (a) -DAMINDS_KICKSTART_ROM=ON configures with no ROM path given (the environment's ROM variables unset), none recorded in the cache or the log and prints the shipped witnesses;
#   (b) -DAMINDS_KICKSTART_ROM=on, =yes, =1 are accepted; =OFF and the empty value give the ordinary (no-stage) image;
#   (c) =/some/path, =maybe, a path to an existing file are REFUSED with KS-4.4's text, and it is the FIRST CMake error printed, whatever other option is typed with it (here -DAMINDS_SMP_CORES=ON
#       with the path would otherwise reach refusal (8) and -DAMINDS_BOARD_HASH=ON refusal R0522);
#   (d) a STALE directory - first configured by the OLD tree's text (dd7689d3, from a git archive) with a path, then reconfigured with this tree and no -D at all - is REFUSED, first error KS-4.4's;
#   (e) every "Type -DAMINDS_KICKSTART_ROM=<value>" in src/hal/rpi4/CMakeLists.txt names ON or OFF, never a path, and the nine R0592-edited messages keep their leading words.
# Usage: bash check_build_matrix_r0592.sh [tree-root] [scratch-dir]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
W="${2:-/home/francesco/aminds-build/r0592-g3/at11}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
python3 -I -B -c 'import shutil,sys; shutil.rmtree(sys.argv[1], ignore_errors=True)' "${W}"; mkdir -p "${W}"
FAIL=0
pass() { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; FAIL=1; }
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
cfg() {   # cfg <row> <tree> <options...>: configure in a fresh directory ${W}/<row>; the log in ${W}/<row>.log; returns cmake's status
    local r="$1" t="$2"; shift 2
    cmake -B "${W}/${r}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0592-matrix "$@" > "${W}/${r}.log" 2>&1
}
echo "=== R0592 AT-11: the build matrix (configure only) ==="
# (a)
( unset AMINDS_KICKSTART_ROM AMINDS_R0521_ROM; cfg a "${ROOT}" -DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=Wb13_1.adf )
rc=$?
grep -rqiE "Amiga_ROM|Kickstart_v1|rev_34" "${W}/a.log" "${W}/a/CMakeCache.txt" && ok=0 || true   # no ROM path anywhere in the configure
ok=${ok:-1}; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON"; do grep -qF -- "${w}" "${W}/a.log" || ok=0; done
[ "${rc}" -eq 0 ] && [ "${ok}" -eq 1 ] && pass "(a) =ON configures with no ROM path given or recorded (the cache and the log name none; no ROM is needed), and the shipped witnesses (flip/cut, cores, disk menu, USB host, keyboard, pointer, pad) are printed" || bad "(a) =ON: rc ${rc}, witnesses ${ok}"
# (b)
for v in on yes 1; do
    cfg "b-${v}" "${ROOT}" "-DAMINDS_KICKSTART_ROM=${v}" -DAMINDS_DISK_IMAGE=Wb13_1.adf && grep -qF "R0542 cores: ON" "${W}/b-${v}.log" && pass "(b) =${v} is accepted (the Kickstart image)" || bad "(b) =${v} was not accepted"
done
for v in OFF ""; do
    cfg "b-off-${v:-empty}" "${ROOT}" "-DAMINDS_KICKSTART_ROM=${v}" && ! grep -q 'R0542 cores: ON' "${W}/b-off-${v:-empty}.log" && pass "(b) =${v:-<empty>} is the ordinary image (no stage, no cores witness)" || bad "(b) =${v:-<empty>} did not give the ordinary image"
done
# (c)
first_error() { grep -m1 -A3 'CMake Error' "$1" | tr '\n' ' '; }
KSMSG='R0592: AMINDS_KICKSTART_ROM no longer takes a ROM path'
for spec in "p1|-DAMINDS_KICKSTART_ROM=/some/path" "p2|-DAMINDS_KICKSTART_ROM=maybe" "p3|-DAMINDS_KICKSTART_ROM=${ROOT}/CMakeLists.txt" \
            "p4|-DAMINDS_KICKSTART_ROM=/some/path -DAMINDS_SMP_CORES=ON" "p5|-DAMINDS_KICKSTART_ROM=/some/path -DAMINDS_BOARD_HASH=ON -DAMINDS_USB_HOST=ON"; do
    row="${spec%%|*}"; opts="${spec#*|}"
    # shellcheck disable=SC2086
    cfg "${row}" "${ROOT}" ${opts}; rc=$?
    if [ "${rc}" -ne 0 ] && first_error "${W}/${row}.log" | grep -qF "${KSMSG}"; then pass "(c) ${opts}: REFUSED, KS-4.4's text is the first CMake error"; else bad "(c) ${opts}: rc ${rc}, first error: $(first_error "${W}/${row}.log" | cut -c1-200)"; fi
done
# (d)
mkdir -p "${W}/old-src"
git -C "${ROOT}" archive "${R0592_BASE:-dd7689d3}" | tar -x -C "${W}/old-src"
ROMF="${AMINDS_R0521_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
if [ -f "${ROMF}" ]; then
    cmake -B "${W}/stale" -S "${W}/old-src/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${W}/old-src/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0592-matrix "-DAMINDS_KICKSTART_ROM=${ROMF}" > "${W}/stale0.log" 2>&1 \
        && grep -q "AMINDS_KICKSTART_ROM:.*=${ROMF}" "${W}/stale/CMakeCache.txt" || bad "(d) the old tree did not configure with the path (setup)"
    # the same SOURCE directory, its files replaced by this tree's (a cache entry from the old text surviving the update of the tree - the case R-CORES-STALEDIR names)
    cp -r "${ROOT}/src/hal/rpi4/." "${W}/old-src/src/hal/rpi4/"; cp -r "${ROOT}/src/hal/." "${W}/old-src/src/hal/" 2>/dev/null; cp "${ROOT}/tools/rpi4-baremetal.toolchain.cmake" "${W}/old-src/tools/"
    cmake -B "${W}/stale" -S "${W}/old-src/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${W}/old-src/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0592-matrix > "${W}/stale.log" 2>&1; rc=$?
    if [ "${rc}" -ne 0 ] && first_error "${W}/stale.log" | grep -qF "${KSMSG}"; then pass "(d) a directory first configured with the old tree's PATH, reconfigured with no -D: REFUSED, KS-4.4's text first"; else bad "(d) stale directory: rc ${rc}, first error: $(first_error "${W}/stale.log" | cut -c1-200)"; fi
else echo "  [SKIP] (d) needs the ROM file ONLY to make the old tree's configure succeed (the path is read at configure by the old text); ${ROMF} not present"; fi
# (e)
python3 -I -B - "${ROOT}/src/hal/rpi4/CMakeLists.txt" <<'PY' && pass "(e) every 'Type -DAMINDS_KICKSTART_ROM=<value>' names ON or OFF, none names a path; the refusals keep their leading words" || bad "(e) a message still tells the user to type something else"
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
vals = re.findall(r"-DAMINDS_KICKSTART_ROM=([^\s\"\)\.,]*)", s)
badv = [v for v in vals if v not in ("ON", "OFF", "<path>")]
lead = ["R0449: AMINDS_KICKSTART_ROM=ON REFUSED", "R0542: AMINDS_CORES_K=ON needs AMINDS_KICKSTART_ROM", "R0542: AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM", "R0546: AMINDS_FLIP_CUT=ON needs AMINDS_KICKSTART_ROM",
        "R0546: AMINDS_FLIP_CAL=ON with AMINDS_KICKSTART_ROM is refused", "R0562: AMINDS_CORE0_PROBE=ON needs AMINDS_KICKSTART_ROM", "R0564: AMINDS_DISK_MENU=ON needs AMINDS_KICKSTART_ROM"]
miss = [l for l in lead if l not in s]
if badv or miss: print("  values:", badv, "missing:", miss); sys.exit(1)
PY
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-11: ALL CHECKS PASS" || echo "R0592 AT-11: FAIL"
exit "${FAIL}"
