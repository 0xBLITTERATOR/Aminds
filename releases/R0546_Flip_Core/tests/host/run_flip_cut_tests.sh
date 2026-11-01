#!/usr/bin/env bash
#
# run_flip_cut_tests.sh - R0546 Gate 3 part B, T-CUT (ADR-0084 D6, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b;
# A-Q5 b; A-Q6 b"; specs/flip_core.md 6.3, 13.6). Builds flip_cut_pict.c twice against the REAL driver and the REAL ks_cut and runs the three titles
# at full length (the ROM and the diskettes READ IN PLACE, never copied):
#   cut on  (AM_CORES_FLIP_CUT), five buffers: every publication equals, row by row, the independent reference's snapshot of the unit its cut closed
#           (mismatch=0: one field - or one laced pair - per published frame, T2 absent); mix=0; cdrop=0 (the idealised core 2); and the chain is
#           R0528's Form C chain: State of the Art 6eae654487e52c53 over 12,800 flips, Capricorn One 864df0cdceb7dd1d over 11,265 (12,000 fields),
#           Workbench 1.3 94c8e9d2640d11e7 over 6,000. Also State of the Art with six buffers: the same chain (the frame's content does not
#           depend on the count).
#   cut off (the governor's cut, the measurement image's and G's), five buffers: mix equals the independent count of wrap-spanning steps -
#           1,074 on State of the Art (ADR-0072 Context 12), 0 on the other two; cdrop=0.
#   [R0549 / ADR-0036 Amendment A3 (Francesco 2026-11-01): the machine's pictures changed with the corrected Reference, so the chains and
#   the count of wrap-spanning steps above are R0546's values on the old machine. Re-derived on R0549's machine and amended in the TABLE and
#   in the mutant check below: State of the Art 2a9480095c4b757f (cut; was 6eae654487e52c53), Capricorn One c73ac2db51a730b5 (was
#   864df0cdceb7dd1d), Workbench 1.3 3add5292f4a0cca3 (was 94c8e9d2640d11e7); the wrap-spanning steps of State of the Art 1,000 (was 1,074).
#   The flip counts (12,800, 11,265, 6,000), mismatch=0, mix=0 with the cut and mix = the independent count without it are unchanged; the
#   Capricorn One and Workbench 1.3 chains equal R0528's Form H harness (pict.c MODE_FORMH) on the same machine (R0549 docs/gate4_host.md).]
#   --unit  the synthetic cases (cut build): not started, the parity at the marker, the lace gate, the closing buffer never drawn into.
#   --mutants  SPEC 6.3's mutants, each planted in a scratch copy and each required to be KILLED (a failed case or a wrong line): ks_cut without
#           its g_fc_active test; the cut ignores lace/lof; the cut without the gate; set_field after the rows (ks_cut without it); the closing
#           buffer drawn into; and the marker not zeroing the after-marker count. "The hook installed before fc_start" is not representable here (the
#           install site is main.c's fc_start, which this harness does not contain): tests/check_flip_mbox.sh M8's mutant kills it, statically.
# The one substitution in the scratch copy of the driver: the publication stamp reads cntvct_el0, as run_fb_flip_core_test.sh does (this host
# traps EL0 reads of the physical counter). Usage: bash run_flip_cut_tests.sh [--mutants] [HOST_BUILD_DIR]   (HOST_BUILD_DIR holds
# libaminds_machine.a; without it the library is built in a scratch directory). Exit 0 iff every expectation holds.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
MUT=0; [ "${1:-}" = "--mutants" ] && { MUT=1; shift; }
HB="${1:-}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"; ADF="${AMINDS_ADF_DIR:-/home/francesco/Amiga_Floppy}"
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] an aarch64 host is required (the driver's cache maintenance is AArch64)"; exit 2; }
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required (read in place): ${ROM}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_tcut.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
if [ -z "${HB}" ]; then
    cmake -S "${ROOT}" -B "${X}/host" -DCMAKE_BUILD_TYPE=Release > "${X}/host.cfg" 2>&1 && cmake --build "${X}/host" -j3 --target aminds_machine > "${X}/host.build" 2>&1 \
        || { echo "[FAIL] the host machine library did not build"; exit 2; }
    HB="${X}/host"
fi
[ -f "${HB}/libaminds_machine.a" ] || { echo "[FAIL] no libaminds_machine.a in ${HB}"; exit 2; }
prepare() {   # prepare <dir> <main.c> <am_fb_rpi4.c>: the extraction of ks_cut and the scratch driver
    local d="$1" mc="$2" fb="$3" n
    mkdir -p "$d"
    n=$(grep -c '^static void ks_cut(void \*ctx)$' "${mc}")
    [ "${n}" = 1 ] || { echo "[FAIL] main.c holds ${n} definitions of ks_cut (want 1)"; return 1; }
    awk '/^static void ks_cut\(void \*ctx\)$/,/^}/' "${mc}" > "$d/ks_cut_extracted.h"
    sed 's/mrs %0, cntpct_el0/mrs %0, cntvct_el0/' "${fb}" > "$d/am_fb_rpi4.c"
    [ "$(grep -c 'cntvct_el0' "$d/am_fb_rpi4.c")" = 1 ] || { echo "[FAIL] the one counter substitution did not apply exactly once"; return 1; }
}
build() {   # build <dir> <out> [-D...]
    local d="$1" o="$2"; shift 2
    gcc -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-unused-function "$@" -DAM_CORES_FLIP -I"$d" -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" \
        -o "$o" "${HERE}/flip_cut_pict.c" "${HB}/libaminds_machine.a" -lm
}
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"
FAIL=0
pass() { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; FAIL=1; }
get() { printf '%s' "$1" | grep -o "$2=[0-9a-f]*" | cut -d= -f2; }
prepare "${X}/real" "${ROOT}/src/hal/rpi4/main.c" "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" || exit 2
build "${X}/real" "${X}/cut" -DAM_CORES_FLIP_CUT || { echo "[FAIL] the cut build"; exit 2; }
build "${X}/real" "${X}/nocut" || { echo "[FAIL] the cut-off build"; exit 2; }
echo "=== R0546 T-CUT: the cut at the field marker over the real driver and the real ks_cut (ADR-0084 D6; SPEC 6.3) ==="
if [ "${MUT}" -eq 0 ]; then
    if "${X}/cut" --unit > "${X}/unit.out" 2>&1; then pass "--unit: $(grep -c '\[PASS\]' "${X}/unit.out") synthetic cases (not started; the parity at the marker; the lace gate; the closing buffer never drawn into; the after-marker count)"
    else bad "--unit: $(grep '\[FAIL\]' "${X}/unit.out" | head -2 | tr '\n' ' ')"; fi
    sed 's/^/      /' "${X}/unit.out"
    run() { "$1" "${ROM}" "${ADF}/$2" "$3" "$4" 2>&1 | tail -1; }
    while IFS='|' read -r lab exe adf n nb chain flips span; do
        [ -n "${lab}" ] || continue
        o=$(run "${X}/${exe}" "${adf}" "${n}" "${nb}"); echo "    ${lab}: ${o}"
        if [ "${exe}" = cut ]; then
            [ "$(get "$o" chain)" = "${chain}" ] && [ "$(get "$o" flips)" = "${flips}" ] && [ "$(get "$o" mix)" = 0 ] && [ "$(get "$o" mismatch)" = 0 ] && [ "$(get "$o" cdrop)" = 0 ] \
                && pass "${lab}: cut on, ${nb} buffers: ${flips} publications, each equal row by row to its unit's reference snapshot (mismatch 0), mix 0, cdrop 0, chain ${chain} = R0528's Form C" \
                || bad "${lab}: want chain=${chain} flips=${flips} mix=0 mismatch=0 cdrop=0; got ${o}"
        else
            [ "$(get "$o" mix)" = "${span}" ] && [ "$(get "$o" span)" = "${span}" ] && [ "$(get "$o" cdrop)" = 0 ] \
                && pass "${lab}: cut off, ${nb} buffers: mix ${span} = the independent count of wrap-spanning steps (${span}), cdrop 0" \
                || bad "${lab}: want mix=span=${span} cdrop=0; got ${o}"
        fi
    done <<'TABLE'
sota-cut|cut|State of the Art (Spaceballs).adf|12800|5|2a9480095c4b757f|12800|
capricorn-cut|cut|Capricorn One (Cydonia).adf|12000|5|c73ac2db51a730b5|11265|
wb13-cut|cut|Wb13_1.adf|6000|5|3add5292f4a0cca3|6000|
sota-cut-6|cut|State of the Art (Spaceballs).adf|12800|6|2a9480095c4b757f|12800|
sota-nocut|nocut|State of the Art (Spaceballs).adf|12800|5|||1000
capricorn-nocut|nocut|Capricorn One (Cydonia).adf|12000|5|||0
wb13-nocut|nocut|Wb13_1.adf|6000|5|||0
TABLE
else
    # each mutant: an edit of main.c's ks_cut or of the driver, then the unit cases and a short run of State of the Art and Capricorn One (the
    # first wrap-spanning step of State of the Art falls before field 300; Capricorn One's laced fields are read over its full 12,000)
    mut() {   # mut <name> <file main|fb> <python-replace old> <new>
        local name="$1" which="$2" old="$3" new="$4" d="${X}/m$RANDOM" mc fb o1 o2 o3 killed=""
        mkdir -p "$d/src"; cp "${ROOT}/src/hal/rpi4/main.c" "$d/src/main.c"; cp "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" "$d/src/am_fb_rpi4.c"
        python3 -I -B - "$d/src/$([ "${which}" = main ] && echo main.c || echo am_fb_rpi4.c)" "${old}" "${new}" <<'PY' || { bad "mutant '${name}' cannot be planted"; return; }
import sys
p, old, new = sys.argv[1], sys.argv[2].encode().decode("unicode_escape"), sys.argv[3].encode().decode("unicode_escape")
s = open(p).read()
if s.count(old) != 1: sys.exit(1)
open(p, "w").write(s.replace(old, new))
PY
        prepare "$d/b" "$d/src/main.c" "$d/src/am_fb_rpi4.c" > /dev/null || { bad "mutant '${name}': cannot prepare"; return; }
        if ! build "$d/b" "$d/cut" -DAM_CORES_FLIP_CUT 2>/dev/null || ! build "$d/b" "$d/nocut" 2>/dev/null; then pass "mutant '${name}' KILLED (it does not build under -Werror)"; return; fi
        "$d/cut" --unit > "$d/u" 2>&1 || killed="${killed} unit($(grep -m1 '\[FAIL\]' "$d/u" | cut -c10-70))"
        o1=$("$d/cut" "${ROM}" "${ADF}/${SOTA}" 1500 5 2>&1 | tail -1)
        [ "$(get "$o1" mix)" = 0 ] && [ "$(get "$o1" mismatch)" = 0 ] || killed="${killed} sota-cut(${o1:0:90})"
        o3=$("$d/nocut" "${ROM}" "${ADF}/${SOTA}" 1500 5 2>&1 | tail -1)
        [ "$(get "$o3" mix)" = "$(get "$o3" span)" ] || killed="${killed} sota-nocut(mix $(get "$o3" mix) span $(get "$o3" span))"
        if [ -z "${killed}" ]; then
            o2=$("$d/cut" "${ROM}" "${ADF}/${CAPR}" 12000 5 2>&1 | tail -1)
            [ "$(get "$o2" chain)" = c73ac2db51a730b5 ] && [ "$(get "$o2" mismatch)" = 0 ] || killed="${killed} capricorn-cut(${o2:0:90})"
        fi
        [ -n "${killed}" ] && pass "mutant '${name}' KILLED by:${killed}" || bad "mutant '${name}' SURVIVED"
    }
    mut "ks_cut without its g_fc_active test" main '    if (!g_fc_active) return;\n    am_fb_rpi4_t *fb' '    am_fb_rpi4_t *fb'
    mut "the cut ignores lace/lof (the log's parity read as progressive, long)" main '    unsigned lace = g_pres_log.field_lace & 1u;\n    unsigned lof = g_pres_log.field_lof & 1u;\n\n    am_fb_rpi4_set_field(fb' '    unsigned lace = 0u;\n    unsigned lof = 1u;\n\n    am_fb_rpi4_set_field(fb'
    mut "the cut without the gate (a cut at every marker)" main '    if (!lace || lof) {\n        (void)fc0_cut(&fb->fc' '    if (1) {\n        (void)fc0_cut(&fb->fc'
    mut "set_field after the rows (ks_cut without it: the rows after the marker keep the old parity)" main '    am_fb_rpi4_set_field(fb, lace, lof);\n    if (!lace || lof) {\n        (void)fc0_cut' '    if (!lace || lof) {\n        (void)fc0_cut'
    mut "the closing buffer drawn into" fb '             ? (uintptr_t)fb->fc.d * (uintptr_t)fb->height * (uintptr_t)fb->pitch' '             ? (uintptr_t)(fb->fc.nclosing ? fb->fc.closing[0] : fb->fc.d) * (uintptr_t)fb->height * (uintptr_t)fb->pitch'
    mut "the marker does not zero the after-marker count" fb '        fb->fc_rows_after_marker[fb->fc.d] = 0u;\n    }\n#ifdef AM_CORES_FLIP_CUT' '        (void)0;\n    }\n#ifdef AM_CORES_FLIP_CUT'
    echo "  [NOTE] 'the hook installed before fc_start' (SPEC 6.3): not representable in this harness (the install site is main.c's fc_start); killed statically by tests/check_flip_mbox.sh --selftest, M8"
fi
echo "T-CUT: $([ "${FAIL}" -eq 0 ] && echo 'every expectation holds' || echo 'FAILURES above')"
exit "${FAIL}"
