#!/usr/bin/env bash
# check_boost_delivery_r0587.sh - R0587 Gate 3 (written) and Gate 4 (run), spec AB-5.1 under his Q3 answer "a: vale la prova già fatta (Recommended)" (docs/gate1/risposte_ratifica.txt):
# no new sitting; the sitting ALREADY MADE (lead-20ms, 2026-12-13, kernel8-r0585-f-spooky-boost on Spooky Town) is the row, and THIS SCRIPT states, by reading, that it covers the delivery. Model in force: Sonnet 5.5.
#   usage: check_boost_delivery_r0587.sh <delivered-folder>        e.g. .../out/kernel8-r0587-shipped
#          check_boost_delivery_r0587.sh --selftest <delivered-folder>   the foreseen failures injected into scratch copies of the real folders (each must fail on its own line)
#   (i)   the sat folder's kernel8-r0585-f-spooky-boost.img has sha256 d4d2844f...0b9d, the same as kernel8-r0585-f-spooky.img, and its own SHA256SUMS agrees;
#   (ii)  the OPTION LINES of the sat folder's config.txt equal the option lines of the DELIVERED folder's config.txt, kernel= aside, and the delivered folder's own SHA256SUMS agrees
#         (the file that goes on the card, not only the repository file), and that file passes check_config_r0587.sh in its delivered form;
#   (iii) the capture logs/r0585_f_spooky_boost.log (sha256 7fc125b2...3f09) reads rule L 77/77, throttled 0, cyc 8.96-9.01e9 through rule_l_reader.py --expect-boost;
#   (iv)  the delivered kernel's bytes are the sha256 685a583b...c1a2 of kernel8-r0585-shipped.img, cmp-identical to it.
# Nothing is copied into /home/francesco/aminds-target-images and nothing is sat. Bare-Metal Target Validation is Francesco's alone.
# Environment (defaults are the real places): SAT_DIR, F_DIR (kernel8-r0585-f-spooky), SHIP_DIR (kernel8-r0585-shipped), CAPTURE.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
IMG=/home/francesco/aminds-target-images
SAT_DIR="${SAT_DIR:-${IMG}/kernel8-r0585-f-spooky-boost}"; F_DIR="${F_DIR:-${IMG}/kernel8-r0585-f-spooky}"; SHIP_DIR="${SHIP_DIR:-${IMG}/kernel8-r0585-shipped}"
CAPTURE="${CAPTURE:-/home/francesco/projects/Aminds/logs/r0585_f_spooky_boost.log}"
F_SHA=d4d2844f9e9a776e6a843c56f2476fb0931e63cc72b9dbfaac867374a8850b9d
SHIP_SHA=685a583b4cf20f88f2666074e8e9144038b4c0b9f9edbb2f0cda68ded26bc1a2
CAP_SHA=7fc125b2f7020f07152b6bc6f05e07b96e26da94a7800c05ce42a24cf7823f09
export TMPDIR="${TMPDIR:-/tmp}"
opts() { grep -v '^#' "$1" | grep -v '^[[:space:]]*$' | grep -v '^kernel=' | tr -d '\r'; }
run() {   # run <delivered-folder>: prints [PASS]/[FAIL] lines, returns 0 iff all pass
    local D="$1" rc=0 dimg dsha f1 f2
    ok() { echo "  [PASS] $1"; }; no() { echo "  [FAIL] $1"; rc=1; }
    f1="$(sha256sum "${SAT_DIR}/kernel8-r0585-f-spooky-boost.img" 2>/dev/null | cut -d' ' -f1)"; f2="$(sha256sum "${F_DIR}/kernel8-r0585-f-spooky.img" 2>/dev/null | cut -d' ' -f1)"
    [ "${f1}" = "${F_SHA}" ] && [ "${f2}" = "${F_SHA}" ] && ok "(i) the sat folder's kernel8-r0585-f-spooky-boost.img and kernel8-r0585-f-spooky.img both have sha256 ${F_SHA:0:8}...${F_SHA: -4}" \
        || no "(i) the sat kernel is not ${F_SHA:0:8}... (boost ${f1:0:12}, f-spooky ${f2:0:12})"
    (cd "${SAT_DIR}" 2>/dev/null && grep -q "kernel8-r0585-f-spooky-boost.img" SHA256SUMS && sha256sum -c --quiet SHA256SUMS >/dev/null 2>&1) && ok "(i) the sat folder's own SHA256SUMS agrees with its files" || no "(i) the sat folder's SHA256SUMS does not agree"
    if [ -f "${D}/config.txt" ] && [ -f "${SAT_DIR}/config.txt" ]; then
        if diff <(opts "${SAT_DIR}/config.txt") <(opts "${D}/config.txt") > /dev/null; then ok "(ii) the option lines of the sat folder's config.txt equal those of the delivered folder's ($(opts "${D}/config.txt" | wc -l) lines, kernel= aside; arm_boost=1 present $(opts "${D}/config.txt" | grep -c '^arm_boost=1$') time)"
        else no "(ii) the option lines differ: $(diff <(opts "${SAT_DIR}/config.txt") <(opts "${D}/config.txt") | grep '^[<>]' | head -3 | tr '\n' ' ')"; fi
        [ "$(opts "${D}/config.txt" | grep -c '^arm_boost=1$')" = 1 ] || no "(ii) the delivered config.txt does not carry exactly one arm_boost=1"
        (cd "${D}" && grep -q " config.txt$" SHA256SUMS && sha256sum -c --quiet SHA256SUMS >/dev/null 2>&1) && ok "(ii) the delivered folder's own SHA256SUMS agrees with its config.txt and kernel" || no "(ii) the delivered folder's SHA256SUMS does not agree (or does not list config.txt)"
        bash "${HERE}/../host/check_config_r0587.sh" "${D}/config.txt" > /dev/null 2>&1 && ok "(ii) the delivered config.txt passes check_config_r0587.sh in its delivered form (A1-A7)" || no "(ii) the delivered config.txt fails check_config_r0587.sh"
    else no "(ii) a config.txt is missing (sat ${SAT_DIR}, delivered ${D})"; fi
    c="$(sha256sum "${CAPTURE}" 2>/dev/null | cut -d' ' -f1)"
    if [ "${c}" = "${CAP_SHA}" ]; then
        out="$(python3 -I -B "${ROOT}/releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py" --expect-boost "${CAPTURE}" 2>&1)"; r=$?
        echo "${out}" | sed -n 's/^summary: /      /p;s/^boost active: /      /p'
        if [ "${r}" = 0 ] && echo "${out}" | grep -q '^summary: 77 windows; 0 fail rule L' && echo "${out}" | grep -q 'RULE L (restated) HOLDS' && echo "${out}" | grep -q '0 on throttled' \
            && echo "${out}" | grep -q '^boost active: median pmu cyc' && echo "${out}" | grep -q 'min 89[0-9]\{8\}, max 90[0-9]\{8\}, 77 windows'; then ok "(iii) the capture (sha256 ${c:0:8}...${c: -4}) reads rule L 77/77, throttled 0, cyc 8.96-9.01e9, --expect-boost HOLDS"
        else no "(iii) the capture does not read as declared (reader rc ${r})"; fi
    else no "(iii) the capture is not at ${CAPTURE} or its sha256 is not ${CAP_SHA:0:8}... (${c:0:12})"; fi
    dimg="$(ls "${D}"/*.img 2>/dev/null | head -1)"; dsha="$(sha256sum "${dimg:-/nonexistent}" 2>/dev/null | cut -d' ' -f1)"
    if [ -n "${dimg}" ] && [ "${dsha}" = "${SHIP_SHA}" ] && cmp -s "${dimg}" "${SHIP_DIR}/kernel8-r0585-shipped.img"; then ok "(iv) the delivered kernel ($(basename "${dimg}")) is sha256 ${SHIP_SHA:0:8}...${SHIP_SHA: -4} and cmp-identical to kernel8-r0585-shipped.img"
    else no "(iv) the delivered kernel is not ${SHIP_SHA:0:8}... / not cmp-identical to kernel8-r0585-shipped.img (${dsha:0:12})"; fi
    return "${rc}"
}
if [ "${1:-}" = --selftest ]; then
    X="$(mktemp -d "${TMPDIR}/r0587_deliv.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
    SRC="${2:-}"; [ -f "${SRC}/config.txt" ] || { echo "[FAIL] selftest needs a delivered folder as the second argument"; exit 2; }
    rc=0
    mk() { rm -rf "${X}/d"; mkdir "${X}/d"; cp "${SRC}"/*.img "${SRC}/config.txt" "${SRC}/SHA256SUMS" "${X}/d/"; }
    sums() { (cd "${X}/d" && sha256sum *.img config.txt > SHA256SUMS); }
    expect_fail() {   # expect_fail <name> <digit>: run must fail, and the failing line must start with that item
        if run "${X}/d" > "${X}/out" 2>&1; then echo "  [FAIL] selftest ${1}: the delivery check PASSED"; rc=1
        elif grep -q "^  \[FAIL\] (${2})" "${X}/out"; then echo "  [PASS] selftest ${1}: fails on item (${2})"; else echo "  [FAIL] selftest ${1}: failed, but not on item (${2})"; cat "${X}/out"; rc=1; fi
    }
    mk; run "${X}/d" > "${X}/out" 2>&1 && echo "  [PASS] selftest M0: the delivered folder passes" || { echo "  [FAIL] selftest M0"; cat "${X}/out"; rc=1; }
    mk; grep -v '^arm_boost=1$' "${X}/d/config.txt" > "${X}/c" && cp "${X}/c" "${X}/d/config.txt"; sums; expect_fail "the arm_boost line removed from the delivered config.txt" ii
    mk; sed 's/^scaling_kernel=8$/scaling_kernel=7/' "${X}/d/config.txt" > "${X}/c" && cp "${X}/c" "${X}/d/config.txt"; sums; expect_fail "a second option changed in the delivered config.txt" ii
    mk; echo "arm_freq=1800" >> "${X}/d/config.txt"; sums; expect_fail "an extra option line (arm_freq) in the delivered config.txt" ii
    mk; echo "# edited after SHA256SUMS was written" >> "${X}/d/config.txt"; expect_fail "the delivered config.txt differs from its own SHA256SUMS" ii
    mk; printf '\x01' | dd of="${X}/d/$(cd "${X}/d" && ls *.img | head -1)" bs=1 seek=100 conv=notrunc 2>/dev/null; sums; expect_fail "one kernel byte changed" iv
    mk; SAT_DIR="${X}/nosat" expect_fail "the sat folder absent" i
    mk; CAPTURE="${X}/no_such.log" expect_fail "the capture absent" iii
    mk; head -c 100000 "${CAPTURE}" > "${X}/cap_short.log" 2>/dev/null; CAPTURE="${X}/cap_short.log" expect_fail "the capture truncated (its sha256 is not the pinned one)" iii
    mk; CAPTURE="/home/francesco/projects/Aminds/logs/r0585_f_spooky.log" expect_fail "the 1.5 GHz capture offered instead of the boost capture" iii
    [ "$rc" = 0 ] && echo "check_boost_delivery_r0587 --selftest: PASS" || echo "check_boost_delivery_r0587 --selftest: FAIL"; exit "$rc"
fi
D="${1:?usage: check_boost_delivery_r0587.sh <delivered-folder> | --selftest <delivered-folder>}"
echo "=== R0587 check_boost_delivery_r0587: ${D} against the sat folder ${SAT_DIR} ==="
if run "${D}"; then echo "check_boost_delivery_r0587: PASS"; exit 0; else echo "check_boost_delivery_r0587: FAIL"; exit 1; fi
