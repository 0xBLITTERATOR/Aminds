#!/usr/bin/env bash
# R0528 T-DIFF: the tree before the change against the changed tree, three titles at the acceptance set's lengths.
#   usage: diff_titles.sh <base-exporter> <changed-exporter> <outdir> [script-file]
# Both exporters are `refexport_new` (the new-machine exporter, the one that drives the machine through am_machine_line_advance
# and writes the barrier file); the base is built from BASE_COMMIT by build_tree.sh. Each runs the three titles at full length
# (12,800 / 12,000 / 6,000 fields) with --rows --audio --barriers --barrier-groups --commit scratch and `cmp` compares the
# manifest, the rows file, the raw audio and the barrier file with groups. EXPECT byte-identical (ADR-0072: the log changes
# when the sinks run, not what they receive). With a script-file (case (c): R0522's t7b_script.txt, all eleven event kinds,
# ending in a key reset - /KBRST - at field 30, so the end-of-reset drain and the reset's samples are exercised) the three titles
# are replaced by one run of Workbench 1.3 for 120 fields with that event script. Exit 0 iff every cmp is identical.
BASE_COMMIT=b95c68e6   # the Gate 3 base: src/include/tools = R0530's 3ebcf283 (git diff 3ebcf283 b95c68e6 -- src include tools is empty)
set -u
BX="$1"; NX="$2"; O="$3"; SCRIPT="${4:-}"
ROOT=$(git rev-parse --show-toplevel)
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
mkdir -p "$O"
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { if [ -n "$SCRIPT" ]; then echo 120; return; fi; case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
job() { # <exporter> <tag> <title>
  local X="$1" tag="$2" t="$3" extra=()
  [ -n "$SCRIPT" ] && extra=(--script "$SCRIPT")
  ( cd "$ROOT" && "$X" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" --stages "golden/$t/stages.txt" --title "$t" --commit scratch \
      --out "$O/$tag.$t.manifest" --rows "$O/$tag.$t.rows" --audio "$O/$tag.$t.audio" --barriers "$O/$tag.$t.bar" --barrier-groups "${extra[@]}" >/dev/null 2>"$O/$tag.$t.err"; echo "$tag $t rc=$?" )
}
export -f job adf_of n_of; export ROM F ROOT O SCRIPT
TITLES="state_of_the_art capricorn_one workbench_13"; [ -n "$SCRIPT" ] && TITLES="workbench_13"
for t in $TITLES; do echo "$BX base $t"; echo "$NX new $t"; done |
  xargs -P4 -L1 bash -c 'job "$0" "$1" "$2"'
rc=0
for t in $TITLES; do
  for k in manifest rows audio bar; do
    if cmp -s "$O/base.$t.$k" "$O/new.$t.$k"; then r=SAME; else r=DIFFERENT; rc=1; fi
    printf '%-18s %-9s %s  %s\n' "$t" "$k" "$r" "$(sha256sum < "$O/new.$t.$k" | cut -c1-16)"
  done
done
# the tree-before-the-change exporter's F lines also equal the golden's (the Frozen Reference's manifests, golden/<title>/manifest.txt): X2
if [ -z "$SCRIPT" ]; then
  for t in $TITLES; do
    grep '^F ' "$O/base.$t.manifest" > "$O/base.$t.F"; grep '^F ' "$ROOT/golden/$t/manifest.txt" > "$O/golden.$t.F"
    if cmp -s "$O/base.$t.F" "$O/golden.$t.F"; then echo "$t: the base exporter's $(wc -l < "$O/base.$t.F") F lines equal golden/$t/manifest.txt's"; else echo "$t: *** the base exporter's F lines differ from the golden's"; rc=1; fi
  done
fi
[ "$rc" = 0 ] && echo "T-DIFF: byte-identical on all outputs" || echo "T-DIFF: DIFFERENCE (returns to Gate 1/2)"
exit $rc
