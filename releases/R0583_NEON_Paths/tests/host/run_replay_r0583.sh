#!/usr/bin/env bash
#
# R0583 T-REPLAY, the titles' half (specs/neon_paths.md revision 4, NP-10.3; ADR-0094 D7). Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
#   run_replay_r0583.sh <build-dir> [fields]      (fields: default 3000, the specification's minimum)
#
# refexport_r0583_st is the serial exporter over aminds_machine_r0583_st: the machine library's sources, the kernels among them, compiled with
# AM_DENISE_SPR_NEON_SELFTEST, so den_sprites runs den_spr_step_scalar on a copy of the eight converters' state AND the kernel on the live
# state at EVERY period of every replayed line, and on the first difference r0583_selftest_hook.c prints the period and exits 70.
#   (W) the witness: the exporter holds am_den_spr_step_neon and the hook am_den_spr_neon_selftest_fail (the comparator is linked, not
#       compiled out);
#   (R) Workbench 1.3, State of the Art, Capricorn One and Spooky Town, <fields> fields each, the ROM and the diskettes read in place: exit 0,
#       no "THE KERNEL DIFFERS" line; and the run's F lines equal the first <fields> F lines of golden/<title>/manifest.txt (the three
#       titles; Spooky Town has no golden: its F lines are printed by count). A difference at any period of any line aborts the run.
set -u
B="$(cd "${1:?build dir}" && pwd)"; N="${2:-3000}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
X="${B}/refexport_r0583_st"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0583_replay.XXXXXX")"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
stages_of() { [ "$1" = spooky ] && return; echo "--stages golden/$1/stages.txt"; }
echo "=== R0583 T-REPLAY on the titles: ${X}, ${N} fields each (ROM sha256 $(sha256sum "${ROM}" | cut -c1-16)..., read in place) ==="
[ -x "${X}" ] || { echo "  [FAIL] ${X} is missing"; exit 1; }
syms=$(nm "${X}" | awk '$2 == "T" {print $3}')
if printf '%s\n' "${syms}" | grep -qx am_den_spr_step_neon && printf '%s\n' "${syms}" | grep -qx am_den_spr_neon_selftest_fail; then
    ok "(W) the exporter holds the kernel and the comparator's hook (AM_DENISE_SPR_NEON_SELFTEST linked)"
else
    bad "(W) the kernel or the hook is not in ${X}"
fi
cd "${ROOT}" || exit 2
for t in workbench_13 state_of_the_art capricorn_one spooky; do
    s=$(date +%s)
    # shellcheck disable=SC2046
    "${X}" --rom "${ROM}" --adf "$(adf_of "$t")" --fields "${N}" $(stages_of "$t") --title "$t" --commit scratch --out "${W}/$t.manifest" > /dev/null 2> "${W}/$t.err"
    r=$?
    e=$(( $(date +%s) - s ))
    if [ "${r}" = 0 ] && ! grep -q 'THE KERNEL DIFFERS' "${W}/$t.err"; then
        ok "(R) ${t}: ${N} fields replayed with both forms at every period, no difference (exit 0, ${e} s)"
    else
        bad "(R) ${t}: exit ${r}: $(grep -m1 'THE KERNEL DIFFERS' "${W}/$t.err" || tail -2 "${W}/$t.err" | tr '\n' ' ')"
    fi
    grep '^F ' "${W}/$t.manifest" > "${W}/$t.F" 2>/dev/null
    nf=$(wc -l < "${W}/$t.F")
    if [ "$t" != spooky ]; then
        grep '^F ' "golden/$t/manifest.txt" | head -n "${nf}" > "${W}/$t.gF"
        if [ "${nf}" -ge "${N}" ] && cmp -s "${W}/$t.F" "${W}/$t.gF"; then ok "(R) ${t}: its ${nf} F lines equal the first ${nf} of golden/${t}/manifest.txt"
        else bad "(R) ${t}: ${nf} F lines, $(cmp -s "${W}/$t.F" "${W}/$t.gF" && echo 'equal to the golden prefix but fewer than asked' || echo 'differing from the golden prefix')"; fi
    else
        [ "${nf}" -ge "${N}" ] && ok "(R) ${t}: ${nf} F lines (no golden for this title; its frames are T-ORACLE's)" || bad "(R) ${t}: only ${nf} F lines"
    fi
done
python3 -I -c 'import shutil,sys; p=sys.argv[1]; assert "/r0583_replay." in p; shutil.rmtree(p)' "${W}"
echo "=== R0583 T-REPLAY on the titles: $([ ${rc} -eq 0 ] && echo PASS || echo FAIL) ==="
exit "${rc}"
