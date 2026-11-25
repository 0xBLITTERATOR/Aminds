#!/usr/bin/env bash
#
# bss_hotloop_r0571.sh - R0571 T-BSS and H1 (specs/external_drives_board.txt 13.10, 9.1-9.3; ADR-0092 D9; his H1 "a: sì, tutte e tre
# (Recommended)"). From a git archive of <commit> outside every repository, SOURCE_DATE_EPOCH fixed, nothing written to the delivery
# directory, the ROM read in place:
#   T-BSS (asserted): the XD board image (F's configuration with -DAMINDS_EXT_DRIVES=ON -DAMINDS_DISK_MENU=OFF) compiles (main.c's XD size
#     assertion, 5,099,392 with AM_CORES, confirmed by the board compiler); so does the XD image without the cores (-DAMINDS_SMP_CORES=OFF:
#     the 1,524,704 assertion) and the XD board-hash image H (its [BM] df<K> branch); tools/check_rpi4_boot_image.sh (this commit's) PASSES on
#     the XD F with 9.1's bound, and the BASE's script (f7e2a83e, today's bound) FAILS on it, at its .bss clause (the bound is what moved);
#     _stack_top inside RAM; nm -S of g_xd_medium and g_xd_io recorded.
#   H1 (information only, R0570's hotloop_r0570.sh method by citation, -DAMINDS_DISK_MENU=OFF in both builds per spec 9.3): F's configuration
#     with AMINDS_EXT_DRIVES=OFF and =ON, the object code of enter_one_cck and the functions R0570 compared, line counts and differing lines.
#     No pass/fail: the obligation stays P3's, on the image P3 ships (R-XD-HOTLOOP).
# Usage: bash bss_hotloop_r0571.sh <commit> <out-dir>          exit 0 iff every T-BSS row passes
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="$(git -C "${REPO}" rev-parse --verify "${1:?usage: bss_hotloop_r0571.sh <commit> <out-dir>}^{commit}")" || exit 2
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
W="${TMPDIR:-/tmp}/r0571-bss"; T="${W}/t"
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree"; exit 2; }; d="$(dirname "${d}")"; done
[ -e "${W}" ] && rm -r "${W}"
mkdir -p "${T}"; git -C "${REPO}" archive "${C}" | tar -x -C "${T}"
git -C "${REPO}" show f7e2a83e:tools/check_rpi4_boot_image.sh > "${W}/check_base.sh"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
echo "=== bss_hotloop_r0571.sh at ${C:0:12}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <name> <cmake args...>
    local n="$1" b="${W}/build-$1"; shift
    cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_KICKSTART_ROM=${ROM}" \
        -DAMINDS_DISK_IMAGE=Wb13_1.adf "$@" > "${OUT}/${n}.cfg.log" 2>&1; local c=$?
    nice -n 19 cmake --build "${b}" -j"${R0571_J:-3}" > "${OUT}/${n}.build.log" 2>&1; local k=$?
    echo "  ${n}: configure exit ${c}, build exit ${k}"
    if [ "${k}" -eq 0 ]; then cp "${b}/kernel8.img" "${OUT}/${n}.kernel8.img"; cp "${b}/aminds_rpi4_boot.elf" "${OUT}/${n}.elf"; fi
    return "${k}"
}
echo "=== T-BSS ==="
build xd -DAMINDS_IMAGE_NAME=r0569-f -DAMINDS_EXT_DRIVES=ON -DAMINDS_DISK_MENU=OFF && pass "the XD F image compiles (the 5,099,392-byte assertion holds on the board compiler)" || fail "the XD F image does not compile"
build xd-nocores -DAMINDS_IMAGE_NAME=r0571-xdn -DAMINDS_EXT_DRIVES=ON -DAMINDS_DISK_MENU=OFF -DAMINDS_SMP_CORES=OFF \
    && pass "the XD image without the cores compiles (the 1,524,704-byte assertion)" || fail "the XD image without the cores does not compile"
build xd-h -DAMINDS_IMAGE_NAME=r0571-xdh -DAMINDS_EXT_DRIVES=ON -DAMINDS_DISK_MENU=OFF -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
    -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON && pass "the XD board-hash image compiles (the [BM] df<K> branch)" || fail "the XD board-hash image does not compile"
if build menu-refused -DAMINDS_IMAGE_NAME=r0571-xdm -DAMINDS_EXT_DRIVES=ON; then fail "AMINDS_EXT_DRIVES=ON with the menu on (its default) was not refused"
else grep -qF "R0571: AMINDS_EXT_DRIVES=ON with AMINDS_DISK_MENU=ON is refused until P3" "${OUT}/menu-refused.cfg.log" \
    && pass "AMINDS_EXT_DRIVES=ON with AMINDS_DISK_MENU=ON is refused at configure, the message saying what to type (X1 a)" || fail "the configure failed without R0571's message"; fi
if [ -f "${OUT}/xd.elf" ]; then
    bash "${T}/tools/check_rpi4_boot_image.sh" "${OUT}/xd.elf" "${OUT}/xd.kernel8.img" > "${OUT}/xd.bootcheck.txt" 2>&1; r=$?
    [ "${r}" -eq 0 ] && pass "check_rpi4_boot_image.sh (this commit's) passes on the XD F: $(grep -m1 '\.bss is' "${OUT}/xd.bootcheck.txt" | sed 's/^ *//')" \
        || fail "check_rpi4_boot_image.sh fails on the XD F: $(grep -m2 FAIL "${OUT}/xd.bootcheck.txt" | tr '\n' ' ')"
    ( cd "${T}" && bash "${W}/check_base.sh" "${OUT}/xd.elf" "${OUT}/xd.kernel8.img" ) > "${OUT}/xd.bootcheck_base.txt" 2>&1
    grep -qE '\[FAIL\] \.bss is [0-9]+ bytes - expected' "${OUT}/xd.bootcheck_base.txt" \
        && pass "the base's check (today's bound) FAILS on the XD F at its .bss clause: $(grep -m1 '\[FAIL\] \.bss' "${OUT}/xd.bootcheck_base.txt" | sed 's/^ *//' | cut -c1-140)" \
        || fail "the base's check did not fail on the XD F's .bss"
    grep -qF '[PASS] _stack_top is above __bss_end and inside RAM' "${OUT}/xd.bootcheck.txt" && pass "_stack_top is above __bss_end and inside RAM on the XD F" || fail "_stack_top"
    echo "  [INFO] nm -S of the XD statics: $(aarch64-none-elf-nm -S "${OUT}/xd.elf" | awk '$4 ~ /^(g_xd_medium|g_xd_io|g_xd_ident|g_xd_cfg|g_xd_cfg_buf|g_swap_unit|g_xd_n|g_xd_sd_ok)(\.|$)/ {printf "%s=0x%s; ", $4, $2}')"
    echo "  [INFO] XD F: kernel8.img $(stat -c %s "${OUT}/xd.kernel8.img") B, sha256 $(sha256sum "${OUT}/xd.kernel8.img" | cut -c1-16)...; $(grep -m1 '__bss_start=' "${OUT}/xd.bootcheck.txt" | sed 's/^ *//')"
fi
echo "=== H1 (information only; R0570's hotloop_r0570.sh method; -DAMINDS_DISK_MENU=OFF in both builds) ==="
build h1-default -DAMINDS_IMAGE_NAME=r0569-f -DAMINDS_EXT_DRIVES=OFF -DAMINDS_DISK_MENU=OFF
if [ -f "${OUT}/h1-default.elf" ] && [ -f "${OUT}/xd.elf" ]; then
    for n in h1-default xd; do
        "${TCBIN}/aarch64-none-elf-nm" -S --size-sort "${OUT}/${n}.elf" | grep -E ' (enter_one_cck|am_bus_elapse|am_bus_cpu_cycle|am_bus_instruction_boundary|am_machine_step)(\.|$)' > "${OUT}/${n}.syms.txt"
        echo "  ${n}: $(tr '\n' ';' < "${OUT}/${n}.syms.txt")"
        for s in $(awk '{print $4}' "${OUT}/${n}.syms.txt"); do
            "${TCBIN}/aarch64-none-elf-objdump" -d --no-show-raw-insn --disassemble="${s}" "${OUT}/${n}.elf" | sed -E 's/^ *[0-9a-f]+:\t//; s/[0-9a-f]{6,} <[^>]*>//g' > "${OUT}/${n}.${s}.dis"
        done
    done
    for f in "${OUT}"/h1-default.*.dis; do
        s="${f#${OUT}/h1-default.}"; s="${s%.dis}"
        [ -f "${OUT}/xd.${s}.dis" ] || { echo "  ${s}: absent in the XD image"; continue; }
        echo "  ${s}: default $(grep -c . "${f}") lines, XD $(grep -c . "${OUT}/xd.${s}.dis") lines, $(diff "${f}" "${OUT}/xd.${s}.dis" | grep -c '^[<>]') differing"
    done
fi
[ -e "${W}" ] && rm -r "${W}"
[ "${FAIL}" -eq 0 ] && echo "R0571 T-BSS: PASS (H1 recorded)" || echo "R0571 T-BSS: FAIL"
exit "${FAIL}"
