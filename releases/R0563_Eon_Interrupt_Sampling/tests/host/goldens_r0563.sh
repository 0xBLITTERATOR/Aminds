#!/usr/bin/env bash
# R0563 (ADR-0023 Amendment A2; spec_rev2 section 6.3; reference/README.md "The procedure", step 6) - REGENERATE AND COMPARE. The three
# acceptance titles re-exported with the CORRECTED Reference (refexport of the build directory, each title's own --title, --stages and length;
# --commit names the code commit) into a scratch directory, and every line compared with golden/:
#   (1) the F lines that differ are EXACTLY Gate 1's 70 (docs/gate1/evidence/prototype_changed_f_lines.txt: Workbench 1.3 68, Capricorn One 1,
#       State of the Art 1), each changed to the prototype's value - nothing more, nothing less, or the release STOPS (spec 6.3);
#   (2) the three END totals are Gate 1's: afad6b6db3edfa06, c2ef45e269d68d29, 6bbc51705a9f06ba;
#   (3) every S line and every other line but the `machine` header is unchanged.
# With --write the regenerated manifests replace golden/<title>/manifest.txt (only after (1)-(3) hold).
# The ROM and the diskettes are read in place, never copied.
#   usage: goldens_r0563.sh <build dir> <work dir> <commit> [--write]
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"; C="${3:?commit}"; WRITE="${4:-}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
EXP="$ROOT/releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_changed_f_lines.txt"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
end_of() { case "$1" in workbench_13) echo afad6b6db3edfa06;; capricorn_one) echo c2ef45e269d68d29;; state_of_the_art) echo 6bbc51705a9f06ba;; esac; }
cd "$ROOT" || exit 2
echo "=== R0563 regenerate-and-compare (refexport $(sha256sum "$B/refexport" | cut -c1-16)..., commit $C; ROM read in place) ==="
for t in workbench_13 capricorn_one state_of_the_art; do
    title=$(sed -n 's/^title //p' "golden/$t/manifest.txt")
    n=$(sed -n 's/^fields //p' "golden/$t/manifest.txt")
    ( nice -n 19 "$B/refexport" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$n" --stages "golden/$t/stages.txt" --title "$title" --commit "$C" \
        --out "$W/$t.manifest" > /dev/null 2> "$W/$t.err"; echo $? > "$W/$t.rc" ) &
done
wait
all_changed=""
for t in workbench_13 capricorn_one state_of_the_art; do
    [ "$(cat "$W/$t.rc")" = 0 ] || { bad "$t: refexport exited $(cat "$W/$t.rc"): $(tail -2 "$W/$t.err" | tr '\n' ' ')"; continue; }
    G="golden/$t/manifest.txt"; N="$W/$t.manifest"; n=$(sed -n 's/^fields //p' "$G")   # (Gate 3: n was the first loop's last value, a script bug found on its first run)
    diff <(grep '^F ' "$G") <(grep '^F ' "$N") | grep '^>' | sed 's/^> //' > "$W/$t.changed"
    nchg=$(grep -c . "$W/$t.changed"); all_changed="$all_changed $t:$nchg"
    [ "$(grep -c '^F ' "$N")" = "$n" ] && ok "$t: $n F lines" || bad "$t: $(grep -c '^F ' "$N") F lines, want $n"
    endn=$(sed -n 's/^END fields [0-9]* total \([0-9a-f]*\).*/\1/p' "$N")
    [ "$endn" = "$(end_of "$t")" ] && ok "$t: END total $endn (Gate 1's; golden's was $(sed -n 's/^END fields [0-9]* total \([0-9a-f]*\).*/\1/p' "$G"))" || bad "$t: END total $endn, want $(end_of "$t")"
    if cmp -s <(grep -v '^F \|^END\|^machine ' "$G") <(grep -v '^F \|^END\|^machine ' "$N"); then ok "$t: every S line and every other header line equal golden's (the machine line excepted)"; else bad "$t: a non-F line differs: $(diff <(grep -v '^F \|^END\|^machine ' "$G") <(grep -v '^F \|^END\|^machine ' "$N") | head -3 | tr '\n' ' ')"; fi
done
cat "$W"/workbench_13.changed "$W"/capricorn_one.changed "$W"/state_of_the_art.changed | LC_ALL=C sort > "$W/all.changed"
grep '^F ' "$EXP" | LC_ALL=C sort > "$W/expected.changed"
if cmp -s "$W/all.changed" "$W/expected.changed"; then
    ok "the changed F lines are EXACTLY Gate 1's 70, byte for byte ($all_changed)"
else
    bad "the changed F lines differ from Gate 1's 70 ($all_changed): THE RELEASE STOPS (spec 6.3)"; diff "$W/expected.changed" "$W/all.changed" | head -10 | sed 's/^/      /'
fi
if [ "$rc" = 0 ] && [ "$WRITE" = "--write" ]; then
    for t in workbench_13 capricorn_one state_of_the_art; do cp "$W/$t.manifest" "golden/$t/manifest.txt"; done
    echo "  golden/*/manifest.txt written from the corrected Reference (commit $C)"
fi
[ "$rc" = 0 ] && echo "R0563 GOLDENS: PASS" || echo "R0563 GOLDENS: FAIL"
exit $rc
