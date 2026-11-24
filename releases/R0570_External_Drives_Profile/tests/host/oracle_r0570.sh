#!/usr/bin/env bash
#
# oracle_r0570.sh - R0570 12.2, 12.3, 12.4 and 12.8 (specs/external_drives_machine.txt; ADR-0091 D9, D1.3 (c), acceptance obligations 2 and
# 5), from ONE build directory, the ROM and the diskettes read IN PLACE; rows and audio deleted once read; nothing but hashes, counts and
# verdicts written. R0565's oracle_r0565.sh shape (releases/R0565_Games_Corrections/tests/host/, read, not modified).
#   (G) 12.2  refexport_xd --machine-profile a500_pal: every F line and END equal golden/<title>/manifest.txt (the three titles);
#   (O) 12.2  oracle frames and oracle audio, refexport_xd's DF0 profile against the Frozen Reference (refexport): VERDICT PASS, epsilon 0;
#   (M) 10.3  refexport_xd --machine-profile a500_pal's manifest byte for byte refexport_new's (the same inputs, the same --commit);
#   (H) 12.4  the barrier files (--barriers, AMBAR2: every barrier's hash, the chain of the eight group hashes) of refexport_xd's DF0
#             profile and of refexport_new cmp-identical, at every barrier of the three titles [Gate 3: the 24-byte form, not the 88-byte
#             --barrier-groups form, every barrier file deleted once compared and its sha256 kept: the host's disk had 2.4 GB free];
#   (T) 12.3  the per-cycle bus trace: r0570_bus_trace_xd (aminds_machine_xd_check: the merged word's invariant asserted at every colour
#             clock's entry; DF0-alone asserted after every step) against r0570_bus_trace_default (aminds_machine): equal trace, stream and
#             end-state digests and no DF0-alone violation, Workbench 1.3 from power-on to its quiescence (golden stage `quiescent`,
#             5,000) and the first 3,000 fields of each demo;
#   (D) 12.8  for each external-drive profile (a500_pal_df1 and a500_pal_df1_df3 with Eon disk B in DF1 by the script; a500_pal_df1_df2
#             empty), Workbench 1.3, 6,000 fields: two refexport_xd runs cmp-identical at every barrier (and in manifest), and the cores
#             schedule (test_cores_xd_export, aminds_machine_cores_xd, the replay on a host worker) equal to the serial one at every barrier
#             [the 24-byte barrier form; the files deleted once compared].
# Usage: bash oracle_r0570.sh <build-dir> <work-dir> [G T D ...]      exit 0 iff every comparison holds   (ORACLE_TITLES selects titles)
set -u
export LC_ALL=C
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"; shift 2
PARTS="${*:-G T D}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
for x in refexport refexport_new refexport_xd oracle r0570_bus_trace_default r0570_bus_trace_xd test_cores_xd_export; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -f "$ROM" ] || { echo "  [FAIL] the Kickstart ROM is missing: $ROM"; exit 1; }
echo "=== R0570 oracle_r0570.sh (build $B; $("$B/refexport_xd" --version); ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., read in place) ==="
echo "  host load $(cut -d' ' -f1-3 /proc/loadavg)"
cd "$ROOT" || exit 2

case " $PARTS " in *" G "*)
for t in ${ORACLE_TITLES:-state_of_the_art capricorn_one workbench_13}; do
    A="$(adf_of "$t")"; [ -f "$A" ] || { bad "the diskette is missing: $A"; continue; }
    st=(); [ -f "golden/$t/stages.txt" ] && st=(--stages "golden/$t/stages.txt")
    ( nice -n 19 "$B/refexport" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/ref.$t.manifest" --rows "$W/ref.$t.rows" --audio "$W/ref.$t.audio" > /dev/null 2> "$W/ref.$t.err"; echo $? > "$W/ref.$t.rc" ) &
    ( nice -n 19 "$B/refexport_new" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/new.$t.manifest" --barriers "$W/new.$t.bar" > /dev/null 2> "$W/new.$t.err"; echo $? > "$W/new.$t.rc" ) &
    ( nice -n 19 "$B/refexport_xd" --machine-profile a500_pal --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/xd.$t.manifest" --rows "$W/xd.$t.rows" --audio "$W/xd.$t.audio" > /dev/null 2> "$W/xd.$t.err"; echo $? > "$W/xd.$t.rc" ) &
    wait
    ( nice -n 19 "$B/refexport_xd" --machine-profile a500_pal --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/xdb.$t.manifest" --barriers "$W/xd.$t.bar" > /dev/null 2> "$W/xdb.$t.err"; echo $? > "$W/xdb.$t.rc" )
    for x in ref new xd xdb; do [ "$(cat "$W/$x.$t.rc")" = 0 ] || bad "$t: $x exited $(cat "$W/$x.$t.rc"): $(tail -2 "$W/$x.$t.err" | tr '\n' ' ')"; done
    nf=$(grep -c '^F ' "$W/xd.$t.manifest")
    nd=$(diff <(grep '^F ' "$W/xd.$t.manifest") <(grep '^F ' "golden/$t/manifest.txt") | grep -c '^[<>]')
    [ "$nd" = 0 ] && [ "$nf" -gt 0 ] && ok "(G) $t: refexport_xd's DF0 profile, $nf F lines equal golden/$t/manifest.txt line by line" || bad "(G) $t: $nd differing F line(s)"
    cmp -s <(grep '^END' "$W/xd.$t.manifest") <(grep '^END' "golden/$t/manifest.txt") && ok "(G) $t: END equal ($(grep '^END' "$W/xd.$t.manifest"))" || bad "(G) $t: END differs"
    v=$("$B/oracle" frames --ref "$W/ref.$t.rows" --new "$W/xd.$t.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(O) $t: oracle frames, the XD DF0 profile against the Frozen Reference: $v" ;; *) bad "(O) $t: oracle frames: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/ref.$t.audio" --new "$W/xd.$t.audio" --manifest "$W/ref.$t.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(O) $t: oracle audio, the XD DF0 profile against the Frozen Reference: $v" ;; *) bad "(O) $t: oracle audio: $v" ;; esac
    cmp -s "$W/xd.$t.manifest" "$W/new.$t.manifest" && ok "(M) $t: refexport_xd --machine-profile a500_pal's manifest is refexport_new's byte for byte ($(wc -l < "$W/xd.$t.manifest") lines, sha256 $(sha256sum "$W/xd.$t.manifest" | cut -c1-16)...)" \
        || bad "(M) $t: the manifests differ: $(diff "$W/xd.$t.manifest" "$W/new.$t.manifest" | head -2 | tr '\n' ' ')"
    cmp -s "$W/xd.$t.bar" "$W/new.$t.bar" && ok "(H) $t: the barrier files are cmp-identical ($(stat -c %s "$W/xd.$t.bar") B, $(( ($(stat -c %s "$W/xd.$t.bar") - 32) / 24 )) barriers, sha256 $(sha256sum "$W/xd.$t.bar" | cut -d' ' -f1))" \
        || bad "(H) $t: the barrier files differ (first byte $(cmp "$W/xd.$t.bar" "$W/new.$t.bar" | head -1))"
    rm -f "$W/ref.$t.rows" "$W/xd.$t.rows" "$W/ref.$t.audio" "$W/xd.$t.audio" "$W/xd.$t.bar" "$W/new.$t.bar"
done
;; esac

case " $PARTS " in *" T "*)
for t in workbench_13:5000 state_of_the_art:3000 capricorn_one:3000; do
    n="${t#*:}"; t="${t%%:*}"; A="$(adf_of "$t")"
    ( nice -n 19 "$B/r0570_bus_trace_default" "$ROM" "$A" "$n" > "$W/trace_def.$t.txt" 2>&1; echo $? > "$W/trace_def.$t.rc" ) &
    ( nice -n 19 "$B/r0570_bus_trace_xd" "$ROM" "$A" "$n" > "$W/trace_xd.$t.txt" 2>&1; echo $? > "$W/trace_xd.$t.rc" ) &
    wait
    d="$(cat "$W/trace_def.$t.txt")"; x="$(cat "$W/trace_xd.$t.txt")"
    echo "    $t ($n fields): default: $d"
    echo "    $t ($n fields): XD:      $x"
    if [ "$(cat "$W/trace_def.$t.rc")" = 0 ] && [ "$(cat "$W/trace_xd.$t.rc")" = 0 ] && [ "${d%% steps*}" = "${x%% steps*}" ] \
            && [ "${x##*df0_alone_violations }" = 0 ] && [ "${d#*steps }" = "${x#*steps }" ]; then
        ok "(T) $t: the per-cycle bus trace, the stream and the end state of the XD DF0 profile equal the default library's over $n fields; the merged word equalled DF0's boundary after every step and the check build's invariant held at every colour clock"
    else bad "(T) $t: the digests differ, a run failed, or the merged word's invariant broke"; fi
done
;; esac

case " $PARTS " in *" D "*)
ln -sfn "$F/Eon (The Black Lotus) B.adf" "$W/eon_b.adf"
printf '0 disk insert df1 %s\n' "$W/eon_b.adf" > "$W/df1_eonb.script"
WB="$(adf_of workbench_13)"
for cfg in "a500_pal_df1 df1_eonb" "a500_pal_df1_df2 -" "a500_pal_df1_df3 df1_eonb"; do
    set -- $cfg; p="$1"; s="$2"; sa=(); [ "$s" != - ] && sa=(--script "$W/$s.script")
    for r in 1 2; do
        ( nice -n 19 "$B/refexport_xd" --machine-profile "$p" --rom "$ROM" --adf "$WB" --fields 6000 "${sa[@]}" --title workbench_13 --commit scratch \
            --out "$W/det$r.$p.manifest" --barriers "$W/det$r.$p.bar" > /dev/null 2> "$W/det$r.$p.err"; echo $? > "$W/det$r.$p.rc" ) &
    done
    ( nice -n 19 "$B/test_cores_xd_export" --machine-profile "$p" --rom "$ROM" --adf "$WB" --fields 6000 "${sa[@]}" --title workbench_13 --commit scratch \
        --out "$W/core.$p.manifest" --barriers "$W/core.$p.bar" > /dev/null 2> "$W/core.$p.err"; echo $? > "$W/core.$p.rc" ) &
    wait
    for x in det1 det2 core; do [ "$(cat "$W/$x.$p.rc")" = 0 ] || bad "(D) $p: $x exited $(cat "$W/$x.$p.rc"): $(tail -2 "$W/$x.$p.err" | tr '\n' ' ')"; done
    nb=$(( ($(stat -c %s "$W/det1.$p.bar") - 32) / 24 ))
    cmp -s "$W/det1.$p.bar" "$W/det2.$p.bar" && cmp -s "$W/det1.$p.manifest" "$W/det2.$p.manifest" \
        && ok "(D) $p (DF1 ${s}): two runs identical at every barrier ($nb barriers, sha256 $(sha256sum "$W/det1.$p.bar" | cut -d' ' -f1)) and in manifest; $(grep '^xd: ' "$W/det1.$p.err")" \
        || bad "(D) $p: two runs differ ($(cmp "$W/det1.$p.bar" "$W/det2.$p.bar" | head -1))"
    # [Gate 3 correction (docs/gate3_record.txt T8): the cores exporter ends its run ONE line advance after the serial one (the field end is
    #  delivered behind Denise, ADR-0085), so its barrier file has more records at the end and its footer line "barriers N writes M"
    #  differs; shown on the DEFAULT libraries by cores_end_r0570.sh. "Equal at every barrier" is therefore read as: the serial barrier
    #  stream is a BYTE PREFIX of the cores one, and the manifests are identical but for the footer line. Was: whole-file equality.]
    nc=$(( ($(stat -c %s "$W/core.$p.bar") - 32) / 24 ))
    cmp -s -n "$(stat -c %s "$W/det1.$p.bar")" "$W/det1.$p.bar" "$W/core.$p.bar" && diff <(grep -v '^barriers ' "$W/det1.$p.manifest") <(grep -v '^barriers ' "$W/core.$p.manifest") > /dev/null \
        && ok "(D) $p: the cores schedule (aminds_machine_cores_xd) equals the serial one at every barrier the serial run has ($nb of the cores run's $nc; the cores run's end one line later, as the default libraries' is) and in manifest but for the footer line" \
        || bad "(D) $p: the cores run differs from the serial one inside the serial stream or outside the footer line ($(cmp -n "$(stat -c %s "$W/det1.$p.bar")" "$W/det1.$p.bar" "$W/core.$p.bar" 2>&1 | head -1))"
    grep -q '^xd: ' "$W/core.$p.err" || bad "(D) $p: the cores run printed no footer"
    rm -f "$W/det1.$p.bar" "$W/det2.$p.bar" "$W/core.$p.bar"
done
;; esac
[ "$rc" = 0 ] && echo "R0570 ORACLE: PASS" || echo "R0570 ORACLE: FAIL"
exit $rc
