#!/usr/bin/env bash
# check_not_shipped_r0589.sh - R0589 Gate 3, AT-4 (ADR-0095 D6, F7): THE DELIVERY GUARD. An unpaced image (AMINDS_UNPACED=ON) is an instrument and NEVER ships; it says what
# it is in its banner (" unpaced=on", AU-4), a string compiled into the image. This script reads a kernel about to be delivered as *-shipped and refuses it if that token is in it.
# Model in force: Opus 5.5.
#   usage: check_not_shipped_r0589.sh <kernel8-....img>     exit 0: no "unpaced=on" in the image (deliverable as far as this guard goes); 1: found (NEVER deliver); 2: unreadable
#          check_not_shipped_r0589.sh --selftest              synthetic images and two mutants of this script, in a scratch directory under TMPDIR
# Its standing home: the constraint line of STATE_OF_THE_ART_MILESTONE_STATE.md ("every freeze that delivers a *-shipped image runs this script on it and records its line") and the
# register row R-UNP-DELIVERY (docs/gate3/state_file_guard_line.txt holds the text the coordinator writes to main).
set -u
TOKEN="unpaced=on"
guard() {   # guard <img>: the one rule
    local img="$1" n
    [ -f "${img}" ] && [ -r "${img}" ] && [ -s "${img}" ] || { echo "check_not_shipped_r0589: ${img}: not a readable non-empty file"; return 2; }
    n="$(strings -a "${img}" | grep -c -F -- "${TOKEN}")"
    if [ "${n}" != 0 ]; then
        echo "check_not_shipped_r0589: REFUSED: ${img} holds \"${TOKEN}\" (${n} string(s)): an unpaced instrument image (ADR-0095 D6); it is NEVER delivered as shipped"
        return 1
    fi
    echo "check_not_shipped_r0589: OK: no \"${TOKEN}\" in $(basename "${img}") (sha256 $(sha256sum "${img}" | cut -c1-16)...)"
    return 0
}
if [ "${1:-}" = --selftest ]; then
    export TMPDIR="${TMPDIR:-/tmp}"
    X="$(mktemp -d "${TMPDIR}/r0589_guard.XXXXXX")"
    SELF="${BASH_SOURCE[0]}"
    cleanup() { for f in u.img f.img e.img mut1.sh mut2.sh out; do [ -e "${X}/${f}" ] && rm -f "${X}/${f}"; done; rmdir "${X}"; }
    trap cleanup EXIT
    rc=0
    pass() { echo "  [PASS] $1"; }; fail() { echo "  [FAIL] $1"; rc=1; }
    # synthetic kernels: binary noise around the banner strings exactly as main.c prints them (the token compiled in as one string literal, _img_cfg)
    { head -c 4096 /dev/zero; printf '=== Aminds IMAGE: r0590-u-sota [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on unpaced=on disk-menu=on usb-host=on] ===\0'; head -c 4096 /dev/zero; } > "${X}/u.img"
    { head -c 4096 /dev/zero; printf '=== Aminds IMAGE: r0590-f [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on] ===\0'; head -c 4096 /dev/zero; } > "${X}/f.img"
    : > "${X}/e.img"
    bash "${SELF}" "${X}/u.img" > "${X}/out" 2>&1; r=$?; [ "${r}" = 1 ] && grep -q "REFUSED" "${X}/out" && pass "S1 an image with unpaced=on is refused (exit 1)" || fail "S1 the unpaced image: exit ${r}"
    bash "${SELF}" "${X}/f.img" > "${X}/out" 2>&1; r=$?; [ "${r}" = 0 ] && pass "S2 the same image without the token passes (exit 0)" || fail "S2 the F image: exit ${r}"
    bash "${SELF}" "${X}/e.img" > "${X}/out" 2>&1; r=$?; [ "${r}" = 2 ] && pass "S3 an empty file is unreadable (exit 2), not deliverable" || fail "S3 the empty file: exit ${r}"
    bash "${SELF}" "${X}/no_such.img" > "${X}/out" 2>&1; r=$?; [ "${r}" = 2 ] && pass "S4 a missing file is unreadable (exit 2)" || fail "S4 the missing file: exit ${r}"
    # mutants: each a copy of this script with ONE change; each must let the unpaced image through, and so be caught by S1's expectation
    awk '{ if ($0 ~ /^    n="\$\(strings -a/) print "    return 0"; else print }' "${SELF}" > "${X}/mut1.sh"
    awk '{ if ($0 == "TOKEN=\"unpaced=on\"") print "TOKEN=\"unpaced=1\""; else print }' "${SELF}" > "${X}/mut2.sh"
    for m in "mut1.sh:the guard always exits 0" "mut2.sh:the guard looks for the wrong token (unpaced=1)"; do
        f="${m%%:*}"; d="${m#*:}"
        cmp -s "${SELF}" "${X}/${f}" && { fail "mutant ${f} (${d}) did not apply"; continue; }
        bash "${X}/${f}" "${X}/u.img" > "${X}/out" 2>&1; r=$?
        [ "${r}" != 1 ] && pass "mutant ${f} (${d}) is KILLED: it lets the unpaced image through (exit ${r})" || fail "mutant ${f} (${d}) SURVIVES"
    done
    [ "${rc}" = 0 ] && echo "check_not_shipped_r0589 --selftest: PASS" || echo "check_not_shipped_r0589 --selftest: FAIL"
    exit "${rc}"
fi
[ $# = 1 ] || { echo "usage: check_not_shipped_r0589.sh <kernel8-....img> | --selftest"; exit 2; }
guard "$1"
