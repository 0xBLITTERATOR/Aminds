#!/usr/bin/env bash
#
# c6_static_count.sh - R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21; spec_delta 5.1, G2 C-6): THE STATIC
# CRITERION on every F image delivered to the sitting, against the same recipe built from the base commit (main without A3).
# For each delivered F folder kernel8-r0563-c<N>-f-<title>/ of <images-dir>:
#   1. the A3 image is rebuilt with -g (CMAKE_C_FLAGS=-g, CMAKE_EXE_LINKER_FLAGS=-g; the investigation's build_g.sh without its lsplit
#      dump) from a git archive of <a3-commit>, with the delivered image's configuration (name r0563a3-f, the folder's diskette); its
#      kernel8.img must be BYTE-IDENTICAL to the delivered kernel, or the row fails (a rebuild that differs is not evidence);
#   2. the base is built the same way from <base-commit> (name and diskette the same), with and without -g (the two must be identical);
#   3. both ELFs are disassembled (objdump -d) and their DWARF lines decoded (objdump --dwarf=decodedline), and c6_attrib.py counts by
#      DWARF attribution: enter_one_cck.part.0, am_bus_cpu_cycle, the instructions attributed to ipl_* inside enter_one_cck, the window
#      stores there, and the poll's fast path read off the disassembly.
# The criteria (spec 5.1): the poll's fast path equal in number to the base's; enter_one_cck.part.0 equal, no window store; am_bus_cpu_cycle
# equal. R0559's r0559_audio_loop_split runs in ctest on the tree. Nothing is booted; nothing is delivered.
#   usage: c6_static_count.sh <a3-commit> <base-commit> <images-dir> <work-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
A3C="$(git -C "${REPO}" rev-parse --verify "${1:?a3 commit}^{commit}")" || exit 2
BC="$(git -C "${REPO}" rev-parse --verify "${2:?base commit}^{commit}")" || exit 2
IMG="$(cd "${3:?images dir}" && pwd)"; mkdir -p "${4:?work dir}"; W="$(cd "$4" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
FAIL=0
disk_of() { case "$1" in sota) echo "State of the Art (Spaceballs).adf";; capricorn) echo "Capricorn One (Cydonia).adf";; wb13) echo "Wb13_1.adf";; spooky) echo "spooky_town_fixed.adf";; eon) echo "Eon (The Black Lotus) A.adf";; esac; }
for c in "${A3C}" "${BC}"; do
    [ -d "${W}/src-${c:0:12}" ] || { mkdir -p "${W}/src-${c:0:12}" && git -C "${REPO}" archive "${c}" | tar -x -C "${W}/src-${c:0:12}" || exit 2; }
    S="${W}/src-${c:0:12}"
    { printf '#include <stdio.h>\n#include <stddef.h>\n#include "aminds/am_machine.h"\nint main(void){\n'
      printf 'printf("chipset %%zu\\ninitialized %%zu\\nipl %%zu\\n", offsetof(am_machine_t, chipset), offsetof(am_machine_t, chipset.initialized), offsetof(am_machine_t, chipset.ipl));\n'
      if grep -q 'ipl_clock_src' "${S}/include/aminds/am_chipset.h" || grep -q 'ipl_hold_until' "${S}/include/aminds/am_chipset.h"; then
        printf 'printf("hold %%zu\\nrqm %%zu\\nrqo %%zu\\nenm %%zu\\neno %%zu\\n", offsetof(am_machine_t, chipset.ipl_hold_until), offsetof(am_machine_t, chipset.ipl_wr_req_mask), offsetof(am_machine_t, chipset.ipl_wr_req_old), offsetof(am_machine_t, chipset.ipl_wr_ena_mask), offsetof(am_machine_t, chipset.ipl_wr_ena_old));\n'
      else printf 'printf("hold 0\\n");\n'; fi
      printf 'printf("external_ipl %%zu\\ncpu_word_cycles %%zu\\n", offsetof(am_machine_t, bus.external_ipl), offsetof(am_machine_t, bus.cpu_word_cycles)); return 0; }\n'; } > "${W}/offs-${c:0:12}.c"
    gcc -std=c17 -DAM_CORES -I"${S}/include" "${W}/offs-${c:0:12}.c" -o "${W}/offs-${c:0:12}" && "${W}/offs-${c:0:12}" > "${W}/offs-${c:0:12}.txt" || { echo "[FAIL] offsets of ${c:0:12}"; exit 2; }
done
sed -i 's/^hold 0$/hold -1/' "${W}/offs-${BC:0:12}.txt"
bbuild() {   # bbuild <tag> <commit> <disk> <g:0|1>     (C6_REUSE=1: a build directory that already holds kernel8.img is reused, not rebuilt)
    local S="${W}/src-${2:0:12}" B="${W}/bg-$1" fl=()
    if [ "${C6_REUSE:-0}" = 1 ] && [ -f "${B}/kernel8.img" ]; then echo "  (reused: ${B##*/}, built by an earlier run of this script from the same source archive)"; return 0; fi
    [ "$4" = 1 ] && fl=(-DCMAKE_C_FLAGS=-g "-DCMAKE_EXE_LINKER_FLAGS=-g")
    rm -rf "${B}"
    cmake -B "${B}" -S "${S}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${S}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0563a3-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" "${fl[@]}" > "${B}.cfg.log" 2>&1 \
      && nice -n 19 cmake --build "${B}" -j"${C6_J:-3}" > "${B}.build.log" 2>&1 || { echo "  [FAIL] build $1"; FAIL=1; return 1; }
}
echo "=== R0563 A3 C-6: A3 ${A3C:0:12} against the base ${BC:0:12}; $(aarch64-none-elf-gcc --version | head -1) ==="
for f in "${IMG}"/kernel8-r0563-c*-f-*/; do
    f="${f%/}"; n="$(basename "${f}")"; t="${n##*-f-}"; disk="$(disk_of "${t}")"
    echo "--- ${n} (${disk})"
    bbuild "a3-${t}" "${A3C}" "${disk}" 1 || continue
    if cmp -s "${W}/bg-a3-${t}/kernel8.img" "${f}/${n}.img"; then echo "  [PASS] the -g rebuild of A3 is byte-identical to the delivered ${n}.img ($(sha256sum "${f}/${n}.img" | cut -d' ' -f1))"
    else echo "  [FAIL] the -g rebuild of A3 ($(sha256sum "${W}/bg-a3-${t}/kernel8.img" | cut -c1-16)) differs from the delivered image: not evidence"; FAIL=1; continue; fi
    bbuild "base-${t}" "${BC}" "${disk}" 1 || continue
    if [ "${C6_REUSE:-0}" = 1 ] && [ -f "${W}/nog-${t}.ok" ]; then echo "  (reused: the base's -g build was byte-identical to its build without -g in an earlier run: $(cat "${W}/nog-${t}.ok"))"
    else
    bbuild "base-nog-${t}" "${BC}" "${disk}" 0 || continue
    cmp -s "${W}/bg-base-${t}/kernel8.img" "${W}/bg-base-nog-${t}/kernel8.img" && { echo "  [PASS] the base's -g build is byte-identical to its build without -g ($(sha256sum "${W}/bg-base-${t}/kernel8.img" | cut -c1-16)...)"; sha256sum "${W}/bg-base-${t}/kernel8.img" | cut -d' ' -f1 > "${W}/nog-${t}.ok"; } \
      || { echo "  [FAIL] the base's -g build differs from its build without -g"; FAIL=1; }
    rm -rf "${W}/bg-base-nog-${t}"
    fi
    for k in a3 base; do
        e="${W}/bg-${k}-${t}/aminds_rpi4_boot.elf"; [ -f "${e}" ] || e="${W}/bg-${k}-${t}/aminds_rpi4_boot"
        aarch64-none-elf-objdump -d "${e}" > "${W}/${k}-${t}.dis"
        aarch64-none-elf-objdump --dwarf=decodedline "${e}" > "${W}/${k}-${t}.lines"
        c="${A3C}"; [ "${k}" = base ] && c="${BC}"
        python3 -I "${HERE}/c6_attrib.py" "${W}/${k}-${t}.dis" "${W}/${k}-${t}.lines" "${W}/src-${c:0:12}" "${W}/offs-${c:0:12}.txt" "${k} ${t} (${c:0:12})" > "${W}/${k}-${t}.attr.txt"
        rm -f "${W}/${k}-${t}.lines"
    done
    sed -n '1,30p' "${W}/a3-${t}.attr.txt" | grep -v '^     ' | sed 's/^/  /'
    sed -n '1,30p' "${W}/base-${t}.attr.txt" | grep -v '^     ' | sed 's/^/  /'
    python3 -I - "${W}/a3-${t}.attr.txt" "${W}/base-${t}.attr.txt" <<'PY' || FAIL=1
import sys, re
def rd(p):
    t = open(p).read()
    g = lambda r: int(re.search(r, t).group(1))
    return {"eoc": g(r"symbol enter_one_cck\.part\.0\s+(\d+)"), "cyc": g(r"symbol am_bus_cpu_cycle\s+(\d+)"),
            "poll": g(r"THE POLL'S FAST PATH: (\d+)"), "ws": g(r"window field's offset attributed to the tick or an ipl_ function: (\d+)"),
            "iplf": g(r"enter_one_cck\.part\.0: (\d+) instructions attributed to the window's functions"),
            "der": g(r"the derivation \(derive_ipl with ipl_level_of\): (\d+) instructions")}
a, b = rd(sys.argv[1]), rd(sys.argv[2]); bad = 0
for k, name in (("poll", "the poll's fast path"), ("eoc", "enter_one_cck.part.0"), ("cyc", "am_bus_cpu_cycle")):
    ok = a[k] == b[k]; bad |= not ok
    print("  [%s] C-6 %s: A3 %d, base %d" % ("PASS" if ok else "FAIL", name, a[k], b[k]))
ok = a["ws"] == 0 and a["iplf"] == 0; bad |= not ok
print("  [%s] C-6 no window store in enter_one_cck.part.0 (window stores %d; instructions of the window's functions there %d)" % ("PASS" if ok else "FAIL", a["ws"], a["iplf"]))
print("  [info] the derivation (derive_ipl + ipl_level_of) in enter_one_cck.part.0: A3 %d, base %d" % (a["der"], b["der"]))
sys.exit(1 if bad else 0)
PY
done
[ "${FAIL}" -eq 0 ] && echo "R0563 A3 C-6: PASS" || echo "R0563 A3 C-6: FAIL"
exit "${FAIL}"
