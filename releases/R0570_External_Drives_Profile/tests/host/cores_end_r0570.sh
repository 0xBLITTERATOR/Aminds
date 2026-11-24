#!/usr/bin/env bash
#
# cores_end_r0570.sh - R0570 12.8, the cores schedule against the serial one: WHERE the two runs differ (a Gate 3 finding of
# oracle_r0570.sh (D), recorded in docs/gate3_record.txt). (D) demanded the whole barrier file and the whole manifest equal; the cores runs
# end with ONE more barrier and a different "barriers N writes M" footer line, the F lines identical. This runner measures, for the DEFAULT
# libraries (refexport_new against refexport_cores: no AM_EXT_DRIVES, so nothing of R0570) and for the XD libraries (refexport_xd against
# test_cores_xd_export, DF1 with Eon disk B), Workbench 1.3, 6,000 fields, --barriers (24-byte records):
#   - the two barrier counts, and whether the serial barrier file is a BYTE PREFIX of the cores one (cmp -n <serial size>);
#   - whether the manifests are identical except the footer line "barriers N writes M" (and the F lines identical);
# every barrier file deleted once compared, its sha256 kept. The ROM and the diskettes read in place.
# Usage: bash cores_end_r0570.sh <build-dir> <work-dir>          exit 0 iff, in BOTH builds, the serial stream is a prefix of the cores
#        stream and the manifests differ at most in the footer line
set -u
export LC_ALL=C
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
WB="$F/Wb13_1.adf"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
for x in refexport_new refexport_cores refexport_xd test_cores_xd_export; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
echo "=== R0570 cores_end_r0570.sh (build $B; host load $(cut -d' ' -f1-3 /proc/loadavg)) ==="
ln -sfn "$F/Eon (The Black Lotus) B.adf" "$W/eon_b.adf"
printf '0 disk insert df1 %s\n' "$W/eon_b.adf" > "$W/df1_eonb.script"
cmpare() {   # cmpare <label> <serial-prefix> <cores-prefix>
    local l="$1" s="$2" c="$3" ns nc sz
    ns=$(( ($(stat -c %s "$s.bar") - 32) / 24 )); nc=$(( ($(stat -c %s "$c.bar") - 32) / 24 )); sz=$(stat -c %s "$s.bar")
    echo "    $l: serial $ns barriers (sha256 $(sha256sum "$s.bar" | cut -d' ' -f1)), cores $nc barriers (sha256 $(sha256sum "$c.bar" | cut -d' ' -f1))"
    echo "    $l: manifest diff: $(diff "$s.manifest" "$c.manifest" | grep '^[<>]' | tr '\n' ' ' | cut -c1-200)"
    if cmp -s -n "$sz" "$s.bar" "$c.bar"; then ok "$l: the serial barrier stream is a byte prefix of the cores one ($ns of $nc barriers equal; $((nc - ns)) more at the cores run's end)"
    else bad "$l: the two barrier streams differ inside the serial one ($(cmp -n "$sz" "$s.bar" "$c.bar" 2>&1 | head -1))"; fi
    if diff <(grep -v '^barriers ' "$s.manifest") <(grep -v '^barriers ' "$c.manifest") > /dev/null; then ok "$l: the manifests are identical but for the footer line 'barriers N writes M' ($(grep -c '^F ' "$s.manifest") F lines equal)"
    else bad "$l: the manifests differ outside the footer line"; fi
    rm -f "$s.bar" "$c.bar"
}
( nice -n 19 "$B/refexport_new" --rom "$ROM" --adf "$WB" --fields 6000 --title workbench_13 --commit scratch --out "$W/def_s.manifest" --barriers "$W/def_s.bar" > /dev/null 2> "$W/def_s.err" ) &
( nice -n 19 "$B/refexport_cores" --rom "$ROM" --adf "$WB" --fields 6000 --title workbench_13 --commit scratch --out "$W/def_c.manifest" --barriers "$W/def_c.bar" > /dev/null 2> "$W/def_c.err" ) &
wait
cmpare "DEFAULT (refexport_new / refexport_cores, the DF0 machine, no AM_EXT_DRIVES)" "$W/def_s" "$W/def_c"
( nice -n 19 "$B/refexport_xd" --machine-profile a500_pal_df1 --rom "$ROM" --adf "$WB" --fields 6000 --script "$W/df1_eonb.script" --title workbench_13 --commit scratch --out "$W/xd_s.manifest" --barriers "$W/xd_s.bar" > /dev/null 2> "$W/xd_s.err" ) &
( nice -n 19 "$B/test_cores_xd_export" --machine-profile a500_pal_df1 --rom "$ROM" --adf "$WB" --fields 6000 --script "$W/df1_eonb.script" --title workbench_13 --commit scratch --out "$W/xd_c.manifest" --barriers "$W/xd_c.bar" > /dev/null 2> "$W/xd_c.err" ) &
wait
cmpare "XD a500_pal_df1, Eon B in DF1 (refexport_xd / test_cores_xd_export)" "$W/xd_s" "$W/xd_c"
[ "$rc" = 0 ] && echo "R0570 CORES END: PASS" || echo "R0570 CORES END: FAIL"
exit $rc
