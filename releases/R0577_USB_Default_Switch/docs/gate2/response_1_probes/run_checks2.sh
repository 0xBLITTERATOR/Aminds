#!/usr/bin/env bash
# R0577 Gate 2 response: further verify-enabled consumers of the declared chain, on the patched git tree - scratch only
set -u
P=/home/francesco/aminds-build/r0577-probe/g2resp; G=$P/gtree; L=$1
export TMPDIR=/home/francesco/aminds-build/tmp
cd "$G"
run() { local n="$1"; shift; ( "$@" ) > "$P/out/$n.$L.out" 2>&1; echo "$n rc=$?" >> "$P/out/summary2.$L.txt"; }
: > "$P/out/summary2.$L.txt"
run off_preprocessed_identity bash releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh
run check_r0558_structure bash releases/R0558_Spooky_Core0/tests/host/check_r0558_structure.sh
run mutate_flip_rules bash releases/R0546_Flip_Core/tests/host/mutate_flip_rules.sh
