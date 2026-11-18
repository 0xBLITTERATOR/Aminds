#!/usr/bin/env bash
#
# stack_eon_identity.sh - the stack of R0563 and R0564 (Francesco 2026-11-18, "a: pila unica (Recommended)"): on Eon's disk A, which
# R0562's oracle_r0562a.sh does not carry, the stack's serial machine (refexport_new) against R0563's alone, byte for byte: the manifest,
# the rows, the raw audio and the barrier stream with groups (the whole-machine hash at every line), then `oracle barriers` identical.
# The host has no menu (R0564 is board code), so this is the "menu never opened" case. 5,700 fields (R0563's Eon length); --commit scratch.
# The ROM and the ADF are read in place; the large files are deleted after reading; only sizes and hash prefixes are printed.
# Usage: bash stack_eon_identity.sh <unchanged-build (R0563)> <candidate-build (the stack)> <work-dir>
set -u
UB="$(cd "${1:?unchanged build}" && pwd)"; B="$(cd "${2:?candidate build}" && pwd)"; W="${3:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
ADF="/home/francesco/Amiga_Floppy/Eon (The Black Lotus) A.adf"
N=5700; rc=0
for x in "$UB/refexport_new" "$B/refexport_new" "$B/oracle"; do [ -x "$x" ] || { echo "  [FAIL] $x is missing"; exit 1; }; done
echo "=== stack Eon identity: candidate $("$B/refexport_new" --version) against unchanged $("$UB/refexport_new" --version); Eon disk A, $N fields ==="
for tag in base ser; do
    X="$UB/refexport_new"; [ "$tag" = ser ] && X="$B/refexport_new"
    ( "$X" --rom "$ROM" --adf "$ADF" --fields "$N" --title eon --commit scratch --out "$W/$tag.manifest" --rows "$W/$tag.rows" --audio "$W/$tag.audio" \
        --barriers "$W/$tag.bar" --barrier-groups > /dev/null 2> "$W/$tag.err"; echo $? > "$W/$tag.rc" ) &
done
wait
for tag in base ser; do [ "$(cat "$W/$tag.rc")" = 0 ] || { echo "  [FAIL] $tag exited $(cat "$W/$tag.rc"): $(tail -2 "$W/$tag.err" | tr '\n' ' ')"; rc=1; }; done
for k in manifest rows audio bar; do
    if cmp -s "$W/base.$k" "$W/ser.$k"; then echo "  [PASS] $k: the stack's is byte-identical to R0563's ($(stat -c %s "$W/ser.$k") bytes, sha256 $(sha256sum < "$W/ser.$k" | cut -c1-16)...)"
    else echo "  [FAIL] $k differs: $(cmp "$W/base.$k" "$W/ser.$k" 2>&1 | head -1)"; rc=1; fi
done
v=$("$B/oracle" barriers --a "$W/base.bar" --b "$W/ser.bar" 2>&1 | tail -1)
case "$v" in *PASS*) echo "  [PASS] oracle barriers, the stack against R0563: $v";; *) echo "  [FAIL] oracle barriers: $v"; rc=1;; esac
echo "  $(grep -c '^F ' "$W/ser.manifest") F lines; $(grep '^END' "$W/ser.manifest")"
rm -f "$W/base.rows" "$W/base.audio" "$W/base.bar" "$W/ser.rows" "$W/ser.audio" "$W/ser.bar"
[ "$rc" = 0 ] && echo "STACK EON IDENTITY: PASS" || echo "STACK EON IDENTITY: FAIL"
exit $rc
