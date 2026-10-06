#!/usr/bin/env bash
# R0530 T-HANG (spec section 3.4): the hang diskette boots to Workbench's quiescent frame on BOTH machines.
#   run_hang_boot.sh <tools-dir> <work-dir>      (tools-dir holds refexport, refexport_new and oracle, e.g. build-r0530)
# Gated on /home/francesco/Amiga_Floppy/card_wbtest_hang.adf existing. It NEVER WRITES that file: it copies it to a scratch directory,
# refuses to run unless the copy's sha256 begins cd013e91f4472812, records the original's sha256 before and after and fails if they differ,
# and hands only the copy to the exporters. The ROM is read in place, never written. No ROM or ADF content byte is printed: hashes, field
# numbers and counts only.
# For the corrected Reference (refexport) and the corrected new machine (refexport_new), 4,000 fields with golden/workbench_13/stages.txt:
#   - the last F line's frame hash equals the last F line's frame hash of golden/workbench_13/manifest.txt (read from the file) and is
#     constant over the last 50 fields (the Oracle's quiescence rule);
#   - the new machine's F lines equal the Reference's, `oracle frames` says VERDICT PASS, and two new-machine runs give identical
#     barrier streams (`oracle barriers`).
# NEGATIVE CONTROL: run against the PRE-change tools it must FAIL and report the hang frame (47db421e..., constant from field 1,808).
set -u
TOOLS="$(cd "${1:?tools dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
ORIG=/home/francesco/Amiga_Floppy/card_wbtest_hang.adf
FIELDS=4000
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
[ -f "$ORIG" ] || { echo "T-HANG: SKIPPED - $ORIG is not present"; exit 0; }
[ -f "$ROM" ]  || { echo "T-HANG: SKIPPED - the Kickstart ROM is not present"; exit 0; }
before=$(sha256sum "$ORIG" | cut -d' ' -f1)
S=$(mktemp -d "$W/hang.XXXXXX")
cp "$ORIG" "$S/hang.adf"
case "$(sha256sum "$S/hang.adf" | cut -c1-16)" in
    cd013e91f4472812) ok "the scratch copy of the diskette is the hang diskette (sha256 cd013e91f4472812...)" ;;
    *) bad "the scratch copy is not the diskette this test is about (sha256 differs): refusing to run"; echo "T-HANG: FAIL"; exit 1 ;;
esac
cd "$REPO" || exit 2
"$TOOLS/refexport"     --rom "$ROM" --adf "$S/hang.adf" --fields $FIELDS --stages golden/workbench_13/stages.txt --title hang --out "$S/ref.manifest"  --rows "$S/ref.rows" > "$S/ref.log" 2>&1 &
"$TOOLS/refexport_new" --rom "$ROM" --adf "$S/hang.adf" --fields $FIELDS --stages golden/workbench_13/stages.txt --title hang --out "$S/new.manifest"  --rows "$S/new.rows" --barriers "$S/new.bar"  > "$S/new.log" 2>&1 &
"$TOOLS/refexport_new" --rom "$ROM" --adf "$S/hang.adf" --fields $FIELDS --stages golden/workbench_13/stages.txt --title hang --out "$S/new2.manifest" --barriers "$S/new2.bar" > "$S/new2.log" 2>&1 &
wait
gold_last=$(grep '^F ' golden/workbench_13/manifest.txt | tail -1 | awk '{print $3}')
for m in ref new; do
    grep '^F ' "$S/$m.manifest" > "$S/$m.F"
    n=$(wc -l < "$S/$m.F")
    last=$(tail -1 "$S/$m.F" | awk '{print $3}')
    tail50=$(tail -50 "$S/$m.F" | awk '{print $3}' | sort -u | wc -l)
    # the first field of the constant tail: how far back does the last frame hash run
    first_const=$(awk -v h="$last" '{ if ($3 == h) { if (!run) { run = 1; start = $2 } } else { run = 0 } } END { print start }' "$S/$m.F")
    echo "  ($m: $n F lines, last frame hash ${last:0:8}..., constant from field $first_const)"
    [ "$n" = "$FIELDS" ] && ok "$m: $FIELDS fields exported" || bad "$m: $n F lines, expected $FIELDS"
    [ "$last" = "$gold_last" ] && ok "$m: the last frame hash equals the last F line's frame hash of golden/workbench_13 (the quiescent Workbench frame)" \
                                || bad "$m: the last frame hash ${last:0:8}... is NOT the golden's quiescent frame (${gold_last:0:8}...)"
    [ "$tail50" = 1 ] && ok "$m: the frame is constant over the last 50 fields (the Oracle's quiescence rule)" || bad "$m: the frame is not constant over the last 50 fields"
done
cmp -s "$S/ref.F" "$S/new.F" && ok "the new machine's F lines equal the Reference's byte for byte" || bad "the new machine's F lines differ from the Reference's"
v=$("$TOOLS/oracle" frames --ref "$S/ref.rows" --new "$S/new.rows" 2>&1 | tail -2 | tr '\n' ' ')
case "$v" in *"VERDICT PASS"*) ok "oracle frames: VERDICT PASS ($v)" ;; *) bad "oracle frames: $v" ;; esac
b=$("$TOOLS/oracle" barriers --a "$S/new.bar" --b "$S/new2.bar" 2>&1 | tail -1)
case "$b" in *PASS*) ok "two new-machine runs are identical at every barrier ($b)" ;; *) bad "oracle barriers: $b" ;; esac
after=$(sha256sum "$ORIG" | cut -d' ' -f1)
[ "$before" = "$after" ] && ok "the original diskette is unchanged (sha256 before = after)" || bad "THE ORIGINAL DISKETTE'S SHA-256 CHANGED"
rm -rf "$S"
if [ $fail = 0 ]; then echo "T-HANG: PASS"; else echo "T-HANG: FAIL"; fi
exit $fail
