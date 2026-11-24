#!/usr/bin/env bash
#
# kickstart_r0570.sh - R0570 12.7 (specs/external_drives_machine.txt; ADR-0091 D1.3 (b), acceptance obligation 4; R-XD-NUMBERS): Kickstart
# 1.3 on the XD machine with each of the four PAL profiles, Workbench 1.3 in DF0 and - for the profiles that have DF1 - *Eon (The Black
# Lotus)* disk B in DF1, every diskette and the ROM read IN PLACE (never written, never copied; the DF1 path reaches the exporter's script
# through a symbolic link in the work directory, because the script grammar splits on spaces - a name, not a copy). Nothing but counts,
# fields, free-byte totals and hashes is written.
#   (K) r0570_kickstart_probe per profile: D1.3 (b)'s facts, each with its pass condition (the probe's PASS/FAIL rows): one identification
#       burst per external line, attached or not; an unattached line selected only in that burst; an attached unit polled after it; with a
#       diskette in DF1, its change latch cleared and its track reads above zero. Figures (fields, counts, free memory) recorded.
#   (X) refexport_xd per profile (Workbench 1.3, 6,000 fields, DF1's diskette inserted at field 0 by the script): the footer line
#       `xd: twosel=<n> pbon_sel3=<n>` recorded (spec 10.4), and the manifest's END; a script naming a unit the profile lacks is a script
#       error (exit 2).
#   (C) the host cost, timed under the caller's lock (run it under `flock -x /home/francesco/aminds-build/.timing.lock`), nice -n 19:
#       refexport_new (the base, RX_NEW_MACHINE) and refexport_xd --machine-profile a500_pal and a500_pal_df1_df3, State of the Art,
#       3,000 fields, three runs each, interleaved per round as on 2026-11-16 (docs/research/osd_drives/experiment_results.txt section 4).
#       Recorded, not asserted.
# Usage: bash kickstart_r0570.sh <build-dir> <work-dir> [K|X|C ...]      exit 0 iff every (K) and (X) pass condition holds
set -u
export LC_ALL=C
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"; shift 2
PARTS="${*:-K X C}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
WB="$F/Wb13_1.adf"; EONB="$F/Eon (The Black Lotus) B.adf"; SOTA="$F/State of the Art (Spaceballs).adf"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
for x in r0570_kickstart_probe refexport_xd refexport_new; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
for f in "$ROM" "$WB" "$EONB" "$SOTA"; do [ -f "$f" ] || { echo "  [FAIL] missing input: $f"; exit 1; }; done
echo "=== R0570 kickstart_r0570.sh (build $B; ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., Eon B sha256 $(sha256sum "$EONB" | cut -c1-16)..., read in place) ==="
echo "  host load $(cut -d' ' -f1-3 /proc/loadavg); refexport_xd $("$B/refexport_xd" --version)"
ln -sfn "$EONB" "$W/eon_b.adf"

case " $PARTS " in *" K "*)
echo "--- (K) Kickstart 1.3, Workbench 1.3 in DF0, 6,000 fields per run"
for cfg in "a500_pal -" "a500_pal_df1 -" "a500_pal_df1 eonb" "a500_pal_df1_df2 -" "a500_pal_df1_df3 -" "a500_pal_df1_df3 eonb"; do
    set -- $cfg; p="$1"; d1="$2"
    log="$W/k_${p}_${d1}.txt"
    if [ "$d1" = eonb ]; then nice -n 19 "$B/r0570_kickstart_probe" "$p" "$ROM" "$WB" 6000 "$EONB" > "$log" 2>&1; else nice -n 19 "$B/r0570_kickstart_probe" "$p" "$ROM" "$WB" 6000 > "$log" 2>&1; fi
    st=$?
    sed 's/^/    /' "$log"
    if [ "$st" -eq 0 ] && grep -q "kickstart_r0570 $p: PASS" "$log"; then ok "(K) $p, DF1 diskette ${d1}: every pass condition of D1.3 (b) holds"
    else bad "(K) $p, DF1 diskette ${d1}: exit $st"; fi
done
;; esac

case " $PARTS " in *" X "*)
echo "--- (X) refexport_xd's footer counters, Workbench 1.3, 6,000 fields"
printf '0 disk insert df1 %s\n' "$W/eon_b.adf" > "$W/df1_eonb.script"
printf '0 disk insert df2 %s\n' "$W/eon_b.adf" > "$W/df2_eonb.script"
for cfg in "a500_pal -" "a500_pal_df1 df1_eonb" "a500_pal_df1_df2 -" "a500_pal_df1_df3 df1_eonb"; do
    set -- $cfg; p="$1"; s="$2"; sa=(); [ "$s" != - ] && sa=(--script "$W/$s.script")
    nice -n 19 "$B/refexport_xd" --machine-profile "$p" --rom "$ROM" --adf "$WB" --fields 6000 "${sa[@]}" --title workbench_13 --commit scratch \
        --out "$W/x_$p.manifest" > /dev/null 2> "$W/x_$p.err"; st=$?
    foot="$(grep '^xd: ' "$W/x_$p.err")"
    echo "    $p (script ${s}): exit $st; $foot; $(grep '^END' "$W/x_$p.manifest"); $(grep '^E ' "$W/x_$p.manifest" | head -2 | sed 's|/[^ ]*eon_b.adf|<eon_b.adf>|' | tr '\n' ' ')"
    [ "$st" -eq 0 ] && [ -n "$foot" ] && ok "(X) $p: refexport_xd ran and printed its footer line" || bad "(X) $p: exit $st, footer '${foot}'"
done
nice -n 19 "$B/refexport_xd" --machine-profile a500_pal_df1 --rom "$ROM" --adf "$WB" --fields 2 --script "$W/df2_eonb.script" --out "$W/x_err.manifest" > /dev/null 2> "$W/x_err.err"; st=$?
[ "$st" -eq 2 ] && grep -q 'does not have' "$W/x_err.err" && ok "(X) a script naming df2 on a500_pal_df1 is a script error: exit 2, '$(head -1 "$W/x_err.err")'" \
    || bad "(X) the script naming df2 on a500_pal_df1: exit $st ($(head -1 "$W/x_err.err"))"
nice -n 19 "$B/refexport_xd" --machine-profile a500_pal_df9 --rom "$ROM" --adf "$WB" --fields 2 --out "$W/x_err2.manifest" > /dev/null 2> "$W/x_err2.err"; st=$?
[ "$st" -eq 2 ] && ok "(X) an unknown --machine-profile is refused: exit 2, '$(head -1 "$W/x_err2.err")'" || bad "(X) an unknown --machine-profile: exit $st"
;; esac

case " $PARTS " in *" C "*)
echo "--- (C) the host cost: State of the Art, 3,000 fields, three runs each, interleaved (ms; host load at start $(cut -d' ' -f1-3 /proc/loadavg))"
for rep in 1 2 3; do
    for cfg in "base refexport_new -" "xd_df0 refexport_xd a500_pal" "xd_df1_df3 refexport_xd a500_pal_df1_df3"; do
        set -- $cfg; n="$1"; x="$2"; p="$3"; pa=(); [ "$p" != - ] && pa=(--machine-profile "$p")
        s=$(date +%s%N); nice -n 19 "$B/$x" "${pa[@]}" --rom "$ROM" --adf "$SOTA" --fields 3000 > /dev/null 2>&1; e=$(date +%s%N)
        echo "    $n rep$rep ms=$(( (e - s) / 1000000 ))"
    done
done
;; esac
[ "$rc" -eq 0 ] && echo "R0570 KICKSTART: PASS" || echo "R0570 KICKSTART: FAIL"
exit "$rc"
