#!/usr/bin/env bash
#
# check_hu_elf.sh - R0577 T-HU-ELF (ADR-0090 Amendment A6.2, A6.6 (A), RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, DS-5.5, DS-5.9, DS-8.4, DS-9.3,
# 16.3, AT-4): THE HASH IMAGE WITH THE USB HOST (H+U), READ ON ITS LINKED ELF. Run by name on a finished build (build_images_r0577.sh's build/h-1, or any H+U build), with the RP2040 image's ELF as the
# OFF reference of the drain check; optionally the pair's build too (the readings DS-4.6/16.3 owe on the shipped image's ELF).
#   E1  tests/check_usb_worker.sh on the H+U ELF: U1-U12, K1-K8, X1-X3, 23 [PASS] and no [FAIL] (core 3 touches no machine state: part (A), DS-5.5)
#   E2  tools/check_rpi4_boot_image.sh on the H+U ELF and kernel8.img: no [FAIL] (the .bss bound included)
#   E3  tests/check_den_worker.sh on the H+U ELF, kind H (the ELF's banner: board-hash=on), where it runs on H's today: 8 [PASS] and the ONE carried failure F-1 (W9-4, "am_denise_replay: bl to
#       den_load_words, outside the allow-list"; not R0577's: it fails identically on the RP2040 image's ELF, i.e. kernel8-r0575-shipped's, as R0567, R0568, R0573 and R0574 recorded), nothing else
#   E4  tests/check_cores_board_structure.sh on the H+U ELF (S1's ELF rule and the source rules), where it runs on H's today: no [FAIL]
#   E5  releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --elf on the H+U ELF: row (g) PASS (core 0's per-line roots reach no usbh_/usb0_/smp_usb function, g_usb_cells excepted;
#       usb0_status_field only from ks_on_status - now through the no-flip branch of DS-5.9 - and usb0_after_status only from guest_run_kickstart: C-10, the companion of part (A) on core 0's side)
#   E6  releases/R0573_USB_Keyboard/tests/host/check_kbd_drain.sh --off <the RP2040 ELF> on the H+U ELF: D1-D5 (the wire's cell is referenced, no uart0_getc_nb, the instruction forms: DS-9.3)
#   E7  DS-5.9's call: in the H+U ELF a function ks_on_status* CALLS usb0_status_field (a bl in its disassembly: the status line's " usb:" field in an image with no flip core; MD7 removes the call - the
#       symbol alone would not show it, the unit keeps the function) and kernel8.img carries the field's " usb:" token, the build identity (board-hash=on id=<40 hex>) and no flip-core=on
#   E8  T-DMA-BOX (DS-8.4, DS-5.11 (i)): the fake xHCI of R0568's T-ENUM (releases/R0568_USB_Enumeration/tests/host/fake_xhc_u.c) still reports "pa() of an address outside usbh_dma" as a violation and its
#       seam accepts only the one block (usbh_hw_dma_ok: pa == FU_PA && len == DMA); the assertion runs in verify's T-ENUM; R0577's mutant MD9 plants an out-of-block address and T-ENUM kills it
#   With --pair <pair build dir>: P1 check_usb_worker.sh (23), P2 check_rpi4_boot_image.sh, P3 check_den_worker.sh (kind C; the carried F-1 only, as E3), P4 tests/check_flip_worker.sh (cores), P5 check_cores_board_structure.sh,
#       P6 check_usbh_structure.sh --elf (g), P7 check_kbd_drain.sh --off <RP2040 ELF> on the pair's ELF.
# Usage: bash check_hu_elf.sh <H+U build dir> <RP2040 aminds_rpi4_boot.elf> [--pair <pair build dir>]        exit 0 iff every row holds
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HU_ROOT:-${HERE}/../../../..}" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
HU="$(cd "${1:?usage: check_hu_elf.sh <H+U build dir> <RP2040 ELF> [--pair <dir>]}" && pwd)"; RPELF="${2:?usage}"; shift 2
PAIR=""; [ "${1:-}" = --pair ] && PAIR="$(cd "$2" && pwd)"
ELF="${HU}/aminds_rpi4_boot.elf"; IMG="${HU}/kernel8.img"
for f in "${ELF}" "${IMG}" "${RPELF}"; do [ -f "${f}" ] || { echo "[FAIL] ${f} is not a file"; exit 2; }; done
LC_ALL=C grep -aqF ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on' "${IMG}" && LC_ALL=C grep -aqF 'board-hash=on' "${IMG}" || { echo "[FAIL] ${IMG} is not an H+U image (usb-* and board-hash=on)"; exit 2; }
LC_ALL=C grep -aqF ' usb-' "${RPELF}" && { echo "[FAIL] ${RPELF} carries a usb- token: it is not the RP2040 image"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0577_huelf.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
export NM="${TCB}/aarch64-none-elf-nm" OBJDUMP="${TCB}/aarch64-none-elf-objdump" RPI4_NM="${TCB}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCB}/aarch64-none-elf-objdump"
FAIL=0
rule() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
run() {   # run <label> <want: N passes or -> <what> <cmd...>: no [FAIL] line, exit 0, and (if N) exactly N [PASS] lines
    local lab="$1" want="$2" what="$3"; shift 3
    (cd "${ROOT}" && "$@") > "${X}/${lab}.out" 2>&1; local rc=$?
    local np nf; np="$(grep -c '\[PASS\]' "${X}/${lab}.out")"; nf="$(grep -c '\[FAIL\]' "${X}/${lab}.out")"
    if [ "${rc}" = 0 ] && [ "${nf}" = 0 ] && { [ "${want}" = - ] || [ "${np}" = "${want}" ]; }; then rule "${lab}" ok "${what}: exit 0, ${np} [PASS], 0 [FAIL] ($(tail -1 "${X}/${lab}.out" | cut -c1-120))"
    else rule "${lab}" bad "${what}: exit ${rc}, ${np} [PASS], ${nf} [FAIL]: $(grep -m3 '\[FAIL\]' "${X}/${lab}.out" | tr '\n' ' ' | cut -c1-400)"; fi
}
echo "=== R0577 check_hu_elf.sh: T-HU-ELF on ${ELF} ==="
echo "  [INFO] banner: $(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${IMG}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
run E1 23 "check_usb_worker.sh on the H+U ELF (U1-U12, K1-K8, X1-X3)" bash tests/check_usb_worker.sh "${ELF}"
run E2 - "check_rpi4_boot_image.sh on the H+U ELF" bash tools/check_rpi4_boot_image.sh "${ELF}" "${IMG}"
den() {   # den <label> <elf> <kind>: the carried F-1 (W9-4 am_denise_replay -> den_load_words) and nothing else, the same distinct offending branches as on the RP2040 ELF
    (cd "${ROOT}" && bash tests/check_den_worker.sh "$2" "$3") > "${X}/$1.out" 2>&1
    (cd "${ROOT}" && bash tests/check_den_worker.sh "${RPELF}" C) > "${X}/$1.rp.out" 2>&1
    local np nf rows br rbr; np="$(grep -c '\[PASS\]' "${X}/$1.out")"; nf="$(grep -c '\[FAIL\]' "${X}/$1.out")"
    rows="$(grep '\[FAIL\]' "${X}/$1.out" | grep -oE 'W9-[0-9]+' | sort -u | tr '\n' ' ')"
    br="$(grep '\[FAIL\]' "${X}/$1.out" | grep -oE '[A-Za-z0-9_.]+: bl to [A-Za-z0-9_.]+' | sort -u | tr '\n' ';')"
    rbr="$(grep '\[FAIL\]' "${X}/$1.rp.out" | grep -oE '[A-Za-z0-9_.]+: bl to [A-Za-z0-9_.]+' | sort -u | tr '\n' ';')"
    if [ "${np}" = 8 ] && [ "${nf}" = 1 ] && [ "${rows}" = "W9-4 " ] && [ "${br}" = "am_denise_replay: bl to den_load_words;" ] && [ "${br}" = "${rbr}" ]; then
        rule "$1" ok "check_den_worker.sh on $2 (kind $3): 8 [PASS] and only the CARRIED F-1 (W9-4 am_denise_replay -> den_load_words), the same offending branch as on the RP2040 image's ELF (kernel8-r0575-shipped's): not R0577's"
    else rule "$1" bad "check_den_worker.sh on $2 (kind $3): ${np} [PASS], ${nf} [FAIL]; rows ${rows}; offending branches '${br}' (the RP2040 ELF's: '${rbr}')"; fi
}
den E3 "${ELF}" H
run E4 - "check_cores_board_structure.sh on the H+U ELF" bash tests/check_cores_board_structure.sh "${ELF}"
(cd "${ROOT}" && bash releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --elf "${ELF}") > "${X}/E5.out" 2>&1
g="$(grep -E '^\s*\[(PASS|FAIL)\] \(g\)' "${X}/E5.out")"
case "${g}" in *"[PASS] (g)"*) rule E5 ok "check_usbh_structure.sh --elf, row (g): ${g#*(g): }";; *) rule E5 bad "check_usbh_structure.sh --elf, row (g): ${g:-absent} $(grep -m2 '\[FAIL\]' "${X}/E5.out" | tr '\n' ' ' | cut -c1-300)";; esac
run E6 - "check_kbd_drain.sh --off <the RP2040 ELF> on the H+U ELF (D1-D5)" bash releases/R0573_USB_Keyboard/tests/host/check_kbd_drain.sh --off "${RPELF}" "${ELF}"
ok=1; why=""
"${OBJDUMP}" -d --no-show-raw-insn "${ELF}" | awk '/^[0-9a-f]+ <.*>:$/ { f = $2 } /\tbl?\t.*<usb0_status_field>/ { print f }' | grep -q '^<ks_on_status' || { ok=0; why="${why} [no bl to usb0_status_field from ks_on_status in the ELF]"; }
LC_ALL=C grep -aqF ' usb: ' "${IMG}" || { ok=0; why="${why} [no ' usb: ' literal in kernel8.img]"; }
LC_ALL=C grep -aqE 'board-hash=on id=[0-9a-f]{40}' "${IMG}" || LC_ALL=C grep -aqE '[0-9a-f]{40}' "${IMG}" || { ok=0; why="${why} [no 40-hex build identity]"; }
LC_ALL=C grep -aoE 'layout=default[ -~]*' "${IMG}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }' | grep -qF ' flip-core=on' && { ok=0; why="${why} [flip-core=on in the banner]"; }
[ "${ok}" = 1 ] && rule E7 ok "ks_on_status calls usb0_status_field in the ELF (DS-5.9's call in the no-flip branch), kernel8.img carries the ' usb: ' field's literal and the build identity, and no flip-core=on" || rule E7 bad "${why}"
FX="${ROOT}/releases/R0568_USB_Enumeration/tests/host/fake_xhc_u.c"
if grep -qF 'fu_vio("pa() of an address outside usbh_dma");' "${FX}" && grep -qE 'int usbh_hw_dma_ok\(uint64_t pa, uint64_t len\) \{ return pa == FU_PA && len == DMA; \}' "${FX}"; then
    rule E8 ok "T-DMA-BOX cited on this tree: fake_xhc_u.c:$(grep -nF 'pa() of an address outside usbh_dma' "${FX}" | cut -d: -f1) reports an address outside usbh_dma as a violation, and usbh_hw_dma_ok (:$(grep -n 'int usbh_hw_dma_ok' "${FX}" | cut -d: -f1)) accepts the one block only; verify's T-ENUM runs it; mutant MD9 shows it kills an out-of-block address"
else rule E8 bad "fake_xhc_u.c no longer holds the out-of-block assertion or the one-block seam"; fi
if [ -n "${PAIR}" ]; then
    PE="${PAIR}/aminds_rpi4_boot.elf"; PI="${PAIR}/kernel8.img"
    echo "  [INFO] the pair: $(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${PI}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
    run P1 23 "check_usb_worker.sh on the pair's ELF" bash tests/check_usb_worker.sh "${PE}"
    run P2 - "check_rpi4_boot_image.sh on the pair" bash tools/check_rpi4_boot_image.sh "${PE}" "${PI}"
    den P3 "${PE}" C
    run P4 - "check_flip_worker.sh on the pair's ELF, cores" bash tests/check_flip_worker.sh "${PE}" cores
    run P5 - "check_cores_board_structure.sh on the pair's ELF" bash tests/check_cores_board_structure.sh "${PE}"
    (cd "${ROOT}" && bash releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --elf "${PE}") > "${X}/P6.out" 2>&1
    g="$(grep -E '^\s*\[(PASS|FAIL)\] \(g\)' "${X}/P6.out")"
    case "${g}" in *"[PASS] (g)"*) rule P6 ok "check_usbh_structure.sh --elf on the pair, row (g): ${g#*(g): }";; *) rule P6 bad "row (g) on the pair: ${g:-absent}";; esac
    run P7 - "check_kbd_drain.sh --off <the RP2040 ELF> on the pair's ELF" bash releases/R0573_USB_Keyboard/tests/host/check_kbd_drain.sh --off "${RPELF}" "${PE}"
fi
[ "${FAIL}" = 0 ] && echo "check_hu_elf: PASS" || echo "check_hu_elf: FAIL"
exit "${FAIL}"
