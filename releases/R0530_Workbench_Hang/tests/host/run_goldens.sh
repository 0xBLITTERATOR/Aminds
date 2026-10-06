#!/usr/bin/env bash
# R0530 T-GOLD and T-BAR (spec section 3.5), Gate 4's instrument.
#   run_goldens.sh <tools-dir> <pre-tools-dir> <work-dir>
# tools-dir is the corrected build (refexport, refexport_new, oracle); pre-tools-dir holds the UNCHANGED machine's refexport_new (the
# pre-change tool, whose sha256 is printed). For each of State of the Art (12,800 fields), Capricorn One (12,000) and Workbench 1.3
# (6,000), the diskettes read IN PLACE:
#   T-GOLD: the corrected refexport's F lines are cmp-equal to golden/<title>/manifest.txt's (the `machine` header line and
#           profile_host.txt are not compared: header identity and host times);
#   T-BAR : the corrected refexport_new's --barriers stream is byte-identical to the unchanged machine's;
#   and the Reference run twice gives identical rows (Manifest 28.5, 31.4: a Reference-correcting release repeats the determinism evidence);
#   git diff --exit-code -- golden/ is clean at the end (the goldens are not edited).
# A T-BAR difference is not a failure by itself but it STOPS Gate 4 for Francesco (A1 "What does not change").
set -u
TOOLS="$(cd "${1:?tools dir}" && pwd)"; PRE="$(cd "${2:?pre-change tools dir}" && pwd)"; W="${3:?work dir}"; mkdir -p "$W"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
cd "$REPO" || exit 2
echo "pre-change refexport_new sha256: $(sha256sum "$PRE/refexport_new" | cut -d' ' -f1)"
echo "corrected  refexport_new sha256: $(sha256sum "$TOOLS/refexport_new" | cut -d' ' -f1)"
for t in state_of_the_art capricorn_one workbench_13; do
    adf="$(adf_of "$t")"; n="$(n_of "$t")"
    echo "--- $t ($n fields)"
    "$TOOLS/refexport"     --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.ref.manifest"  --rows "$W/$t.ref.rows"  > "$W/$t.ref.log"  2>&1 &
    "$TOOLS/refexport"     --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.ref2.manifest" --rows "$W/$t.ref2.rows" > "$W/$t.ref2.log" 2>&1 &
    "$TOOLS/refexport_new" --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.new.manifest"  --rows "$W/$t.new.rows"  --barriers "$W/$t.new.bar" > "$W/$t.new.log" 2>&1 &
    "$PRE/refexport_new"   --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.pre.manifest"  --rows "$W/$t.pre.rows"  --barriers "$W/$t.pre.bar" > "$W/$t.pre.log" 2>&1 &
    wait
    grep '^F ' "golden/$t/manifest.txt" > "$W/$t.golden.F"; grep '^F ' "$W/$t.ref.manifest" > "$W/$t.ref.F"
    if cmp -s "$W/$t.golden.F" "$W/$t.ref.F"; then ok "T-GOLD: the corrected Reference's $(wc -l < "$W/$t.ref.F") F lines are byte-identical to golden/$t/manifest.txt's"; else bad "T-GOLD: $t differs from the golden:"; diff "$W/$t.golden.F" "$W/$t.ref.F" | head -4; fi
    if cmp -s "$W/$t.ref.rows" "$W/$t.ref2.rows"; then ok "the corrected Reference run twice gives identical rows"; else bad "the corrected Reference's two runs differ"; fi
    if cmp -s "$W/$t.pre.bar" "$W/$t.new.bar"; then ok "T-BAR: the corrected new machine's barrier stream ($(grep '^barriers ' "$W/$t.new.manifest" | tr '\n' ' ')) is byte-identical to the unchanged machine's"; else bad "T-BAR: $t - the barrier streams DIFFER (this stops Gate 4 for Francesco)"; fi
    grep '^F ' "$W/$t.new.manifest" > "$W/$t.new.F"
    cmp -s "$W/$t.golden.F" "$W/$t.new.F" && ok "the corrected new machine's F lines equal the golden's" || bad "the corrected new machine's F lines differ from the golden's"
    v=$("$TOOLS/oracle" frames --ref "$W/$t.ref.rows" --new "$W/$t.new.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "oracle frames: $v" ;; *) bad "oracle frames: $v" ;; esac
done
if git diff --exit-code --quiet -- golden/; then ok "git diff --exit-code -- golden/ is clean (the goldens are not edited)"; else bad "golden/ differs from the committed files"; fi
if [ $fail = 0 ]; then echo "T-GOLD/T-BAR: PASS"; else echo "T-GOLD/T-BAR: FAIL"; fi
exit $fail
