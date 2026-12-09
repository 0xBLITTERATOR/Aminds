#!/usr/bin/env bash
#
# R0583 T-LAYOUT (specs/neon_paths.md revision 4, NP-5.8 (b), NP-10.4; mutants MS19-MS21 of NP-11). Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
# The .S kernels cannot evaluate offsetof; the layout headers write every in-block offset ONCE and pin it by _Static_assert in every unit that
# calls a kernel. This test compiles am_denise.c and am_paula.c (-fsyntax-only: a _Static_assert is evaluated there) with AM_SIMD_NEON under
# EVERY configuration the project builds them in - the serial host library, the cores host libraries (AM_CORES), AM_CORES_USB_PAD2, the
# external drives (AM_EXT_DRIVES, with and without AM_CORES), and the board's own flags (-ffreestanding -mgeneral-regs-only -mcpu=cortex-a72
# -DAMINDS_SMP=1, with AM_CORES and AM_CORES_USB_PAD2 on and off) when the board toolchain is installed - and requires every one to build.
# Then each mutant is applied to a COPY of src/machine and include/ and must FAIL the build of the configurations named for it:
#   MS19a  AM_DENN_B1_CTL 16 -> 17 in am_den_neon_layout.h (the structure unchanged)            : every configuration fails (am_denise.c)
#   MS19b  AM_PAN_OP_R 72 -> 73 in am_pa_neon_layout.h                                          : every configuration fails (am_paula.c)
#   MS19c  AM_DENN_B2_OUT 40 -> 41                                                              : every configuration fails
#   MS20   a uint16_t inserted INTO block 1 (before spr_armed) in BOTH am_denise_t texts          : AM_CORES and non-AM_CORES both fail
#   MS20e  a uint16_t inserted BEFORE spr_pos (the spec's literal wording) in both texts          : every configuration BUILDS - by
#          construction an equivalent mutant: the kernel receives &spr_pos[0] and every offset is relative to it, so a member before
#          the block moves nothing the kernel reads (recorded, not counted as a survivor)
#   MS21   a uint16_t inserted between spr_sr_a and spr_sr_b in the AM_CORES text only           : AM_CORES fails, non-AM_CORES builds
# Exit 0 iff every expectation holds.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0583_layout.XXXXXX")"
fail=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; fail=1; }
HOSTCF="-std=c17 -Wall -Wextra -Werror -O2 -fsyntax-only -DAM_SIMD_NEON=1"
BOARDCF="-std=gnu17 -Wall -Wextra -Werror -O3 -ffreestanding -fno-builtin -mgeneral-regs-only -mcpu=cortex-a72 -fsyntax-only -DAMINDS_SMP=1 -DAM_SIMD_NEON=1"
CONFIGS="host-plain|gcc|${HOSTCF}|
host-cores|gcc|${HOSTCF}|-DAM_CORES
host-cores-pad2|gcc|${HOSTCF}|-DAM_CORES -DAM_CORES_USB_PAD2
host-pad2|gcc|${HOSTCF}|-DAM_CORES_USB_PAD2
host-xd|gcc|${HOSTCF}|-DAM_EXT_DRIVES
host-cores-xd|gcc|${HOSTCF}|-DAM_CORES -DAM_EXT_DRIVES"
if [ -x "${TCB}/aarch64-none-elf-gcc" ]; then
    CONFIGS="${CONFIGS}
board-cores|${TCB}/aarch64-none-elf-gcc|${BOARDCF}|-DAM_CORES
board-cores-pad2|${TCB}/aarch64-none-elf-gcc|${BOARDCF}|-DAM_CORES -DAM_CORES_USB_PAD2
board-cores-pad2-xd|${TCB}/aarch64-none-elf-gcc|${BOARDCF}|-DAM_CORES -DAM_CORES_USB_PAD2 -DAM_EXT_DRIVES
board-plain|${TCB}/aarch64-none-elf-gcc|${BOARDCF}|"
    BOARD=1
else
    BOARD=0
fi

# build_all <tree>: prints one "<config> <unit> <rc>" line per compile
build_all() {
    local T="$1" lab cc cf def u
    while IFS='|' read -r lab cc cf def; do
        [ -n "${lab}" ] || continue
        for u in am_denise am_paula; do
            # shellcheck disable=SC2086
            "${cc}" ${cf} ${def} -I"${T}/include" -I"${T}/src/machine" "${T}/src/machine/${u}.c" > "${W}/${lab}.${u}.log" 2>&1
            echo "${lab} ${u} $?"
        done
    done <<< "${CONFIGS}"
}

copy_tree() {   # copy_tree <dir>: the two directories the units read
    mkdir -p "$1/src"
    cp -a "${ROOT}/include" "$1/include"
    cp -a "${ROOT}/src/machine" "$1/src/machine"
}

edit() {   # edit <file> <old> <new> <count>: exact text, exactly <count> occurrences, else the runner stops (never a silent pass)
    python3 -I - "$1" "$2" "$3" "$4" <<'PY' || { echo "  RUNNER ERROR: the mutant's pattern is absent in $1"; exit 3; }
import sys
f, old, new, n = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
t = open(f, encoding='utf-8').read()
if t.count(old) != n:
    sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new))
PY
}

echo "=== R0583 T-LAYOUT: the layout pins in every configuration (board toolchain: $([ ${BOARD} = 1 ] && echo present || echo ABSENT)) ==="
mkdir -p "${W}/base"
copy_tree "${W}/base"
OUT=$(build_all "${W}/base")
NB=$(printf '%s\n' "${OUT}" | awk '$3 != 0' | wc -l)
NT=$(printf '%s\n' "${OUT}" | grep -c .)
if [ "${NB}" -eq 0 ]; then
    ok "T-LAYOUT: am_denise.c and am_paula.c build with AM_SIMD_NEON in all ${NT} unit x configuration cases ($(printf '%s\n' "${OUT}" | awk '{print $1}' | sort -u | tr '\n' ' '))"
else
    bad "T-LAYOUT: ${NB} of ${NT} cases fail: $(printf '%s\n' "${OUT}" | awk '$3 != 0 {print $1 "/" $2}' | tr '\n' ' ')"
    for f in "${W}"/*.log; do [ -s "$f" ] && { echo "    --- $f"; head -5 "$f"; }; done
fi

# mutant <id> <expect: all-fail | cores-only | all-build> <unit> <edit-args...>
mutant() {
    local id="$1" expect="$2" unit="$3"; shift 3
    local T="${W}/m.${id}"
    mkdir -p "${T}"
    copy_tree "${T}"
    "$@" "${T}"
    local out nf ncores nplain
    out=$(build_all "${T}" | awk -v u="${unit}" '$2 == u')
    nf=$(printf '%s\n' "${out}" | awk '$3 != 0' | wc -l)
    ncores=$(printf '%s\n' "${out}" | awk '$1 ~ /cores/ && $3 == 0' | wc -l)
    nplain=$(printf '%s\n' "${out}" | awk '$1 !~ /cores/ && $3 != 0' | wc -l)
    local total; total=$(printf '%s\n' "${out}" | grep -c .)
    case "${expect}" in
        all-fail)   [ "${nf}" -eq "${total}" ] && ok "${id}: ${unit}.c fails to build in all ${total} configurations (killed)" || bad "${id}: ${unit}.c built in $((total - nf)) of ${total} configurations (SURVIVED)";;
        cores-only) [ "${ncores}" -eq 0 ] && [ "${nplain}" -eq 0 ] && ok "${id}: ${unit}.c fails in every AM_CORES configuration and builds in every other (killed where the text changed)" || bad "${id}: AM_CORES builds ${ncores}, non-AM_CORES failures ${nplain}";;
        all-build)  [ "${nf}" -eq 0 ] && ok "${id}: ${unit}.c builds in all ${total} configurations (an EQUIVALENT mutant by construction: base-relative offsets)" || bad "${id}: expected to build everywhere, ${nf} failures";;
    esac
}
m19a() { edit "$1/src/machine/am_den_neon_layout.h" '#define AM_DENN_B1_CTL    16' '#define AM_DENN_B1_CTL    17' 1; }
m19b() { edit "$1/src/machine/am_pa_neon_layout.h" '#define AM_PAN_OP_R    72' '#define AM_PAN_OP_R    73' 1; }
m19c() { edit "$1/src/machine/am_den_neon_layout.h" '#define AM_DENN_B2_OUT    40' '#define AM_DENN_B2_OUT    41' 1; }
m20()  { edit "$1/include/aminds/am_denise.h" '    uint8_t  spr_armed[8];' '    uint16_t r0583_ms20;
    uint8_t  spr_armed[8];' 2; }
m20e() { edit "$1/include/aminds/am_denise.h" '    uint16_t spr_pos[8], spr_ctl[8], spr_data[8], spr_datb[8];' '    uint16_t r0583_ms20e;
    uint16_t spr_pos[8], spr_ctl[8], spr_data[8], spr_datb[8];' 2; }
m21()  {   # the FIRST occurrence is the AM_CORES text (am_denise.h:126 #ifdef AM_CORES precedes :192 #else)
    python3 -I - "$1/include/aminds/am_denise.h" <<'PY' || { echo "  RUNNER ERROR: MS21's pattern"; exit 3; }
import sys
f = sys.argv[1]
t = open(f, encoding='utf-8').read()
old = '    uint16_t spr_sr_a[8], spr_sr_b[8];'
i = t.find(old); j = t.find('#else', t.find('#ifdef AM_CORES\n/* R0541 (ADR-0080 D3.1'))
if t.count(old) != 2 or not (0 <= i < j):
    sys.exit(1)
t = t[:i] + '    uint16_t spr_sr_a[8]; uint16_t r0583_ms21; uint16_t spr_sr_b[8];' + t[i + len(old):]
open(f, 'w', encoding='utf-8').write(t)
PY
}
mutant MS19a all-fail am_denise m19a
mutant MS19c all-fail am_denise m19c
mutant MS19b all-fail am_paula m19b
mutant MS20 all-fail am_denise m20
mutant MS20e all-build am_denise m20e
mutant MS21 cores-only am_denise m21

python3 -I -c 'import shutil,sys; p=sys.argv[1]; assert p.startswith(sys.argv[2]); shutil.rmtree(p)' "${W}" "${TMPDIR:-/tmp}/r0583_layout."
if [ "${fail}" -eq 0 ]; then
    echo "=== R0583 T-LAYOUT: PASS (the pins build everywhere; MS19a-c, MS20 and MS21 killed; MS20e equivalent by construction) ==="
else
    echo "=== R0583 T-LAYOUT: FAIL ==="
fi
exit "${fail}"
