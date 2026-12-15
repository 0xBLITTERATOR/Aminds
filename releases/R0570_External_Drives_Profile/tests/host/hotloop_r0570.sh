#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# hotloop_r0570.sh - R0570 12.9, an OBLIGATION, not a test (specs/external_drives_machine.txt 12.9; ADR-0091 acceptance obligation 6): the
# object code of enter_one_cck (or the function GCC inlines it into) in the XD board build (spec 1.3: F's configuration plus
# -DAMINDS_EXT_DRIVES=ON) compared with the default build's; the difference listed for the Gate 3 record. From a `git archive` of <commit>
# outside every work tree, SOURCE_DATE_EPOCH fixed, the ROM read in place, nothing delivered (no file written under
# /home/francesco/aminds-target-images/).
#   step 1: the default F image (name r0569-f, Wb13_1.adf), built;
#   step 2: the XD F image (the same with -DAMINDS_EXT_DRIVES=ON), built - its configure line and its build log kept whole;
#   step 3: if both link, the symbols holding enter_one_cck's code located (nm; with -flto it is inlined: the callers am_bus_elapse,
#           am_bus_cpu_cycle, am_bus_instruction_boundary are disassembled) and the two disassemblies' sizes and differing lines listed.
# Usage: bash hotloop_r0570.sh <commit> <out-dir>          exit 0 iff both images built (the comparison itself is a record, not a verdict)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="$(git -C "${REPO}" rev-parse --verify "${1:?usage: hotloop_r0570.sh <commit> <out-dir>}^{commit}")" || exit 2
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
W="${TMPDIR:-/tmp}/r0570-hotloop"; T="${W}/t"
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree"; exit 2; }; d="$(dirname "${d}")"; done
[ -e "${W}" ] && rm -r "${W}"
mkdir -p "${T}"; git -C "${REPO}" archive "${C}" | tar -x -C "${T}"
echo "=== hotloop_r0570.sh at ${C:0:12}; $(aarch64-none-elf-gcc --version | head -1) ==="
st=0
for cfg in default:OFF xd:ON; do
    n="${cfg%%:*}"; v="${cfg#*:}"; b="${W}/build-${n}"
    cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0569-f \
        "-DAMINDS_KICKSTART_ROM=ON" -DAMINDS_DISK_IMAGE=Wb13_1.adf "-DAMINDS_EXT_DRIVES=${v}" > "${OUT}/${n}.cfg.log" 2>&1; c=$?
    nice -n 19 cmake --build "${b}" -j"${R0570_J:-3}" > "${OUT}/${n}.build.log" 2>&1; k=$?
    echo "  ${n} (AMINDS_EXT_DRIVES=${v}): configure exit ${c}, build exit ${k}"
    if [ "${k}" -eq 0 ]; then
        cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${OUT}/" 2>/dev/null; mv "${OUT}/kernel8.img" "${OUT}/${n}.kernel8.img"; mv "${OUT}/aminds_rpi4_boot.elf" "${OUT}/${n}.elf"
        echo "    kernel8.img sha256 $(sha256sum "${OUT}/${n}.kernel8.img" | cut -d' ' -f1), $(stat -c %s "${OUT}/${n}.kernel8.img") B"
        grep -m1 -F 'AM_EXT_DRIVES' "${b}/compile_commands.json" > /dev/null 2>&1 && echo "    AM_EXT_DRIVES is in the compile commands" || true
    else
        st=1
        echo "    the first errors:"; grep -E 'error|Error' "${OUT}/${n}.build.log" | head -6 | sed 's/^/      /'
    fi
done
if [ "${st}" -eq 0 ]; then
    for n in default xd; do
        "${TCBIN}/aarch64-none-elf-nm" -S --size-sort "${OUT}/${n}.elf" | grep -E ' (enter_one_cck|am_bus_elapse|am_bus_cpu_cycle|am_bus_instruction_boundary|am_machine_step)(\.|$)' > "${OUT}/${n}.syms.txt"
        echo "  ${n}: $(tr '\n' ';' < "${OUT}/${n}.syms.txt")"
        for s in $(awk '{print $4}' "${OUT}/${n}.syms.txt"); do
            "${TCBIN}/aarch64-none-elf-objdump" -d --no-show-raw-insn --disassemble="${s}" "${OUT}/${n}.elf" | sed -E 's/^ *[0-9a-f]+:\t//; s/[0-9a-f]{6,} <[^>]*>//g' > "${OUT}/${n}.${s}.dis"
        done
    done
    for f in "${OUT}"/default.*.dis; do
        s="${f#${OUT}/default.}"; s="${s%.dis}"
        [ -f "${OUT}/xd.${s}.dis" ] || { echo "  ${s}: absent in the XD image"; continue; }
        echo "  ${s}: default $(grep -c . "${f}") lines, XD $(grep -c . "${OUT}/xd.${s}.dis") lines, $(diff "${f}" "${OUT}/xd.${s}.dis" | grep -c '^[<>]') differing"
    done
fi
[ -e "${W}" ] && rm -r "${W}"
exit "${st}"
