#!/usr/bin/env bash
# R0555 Gate 3 - the tests-first run (specs/denise_behind_by_the_queue.md section 2): each new host test compiled against a build of
# the UNCHANGED tree (its libraries) and run; a compile failure is recorded as a failure (the test names a word the tree lacks).
# Usage: bash tests_first_r0555.sh <build-dir of the unchanged tree> <work-dir>
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
INC="-I $ROOT/include -I $ROOT/releases/R0528_Presentation/tests/host -I $ROOT/releases/R0541_Denise_Core1/tests/host -I $HERE -I $ROOT/tools/refexport"
WRAP="-Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only"
one() {   # <test> <lib> <defines>
    local t="$1" lib="$2" def="$3" r
    if gcc -std=c17 -O2 -Wall -Wextra -Werror $def "-DR0555_LIB_FLAGS=\"$lib (tests-first)\"" $INC "$HERE/$t.c" "$ROOT/tools/refexport/rx_cores.c" "$B/lib$lib.a" -lpthread $WRAP -o "$W/$t" 2> "$W/$t.cc.log"; then
        timeout 1200 "$W/$t" > "$W/$t.out" 2>&1; r=$?
        echo "$t: built; exit $r; $(grep -c '\[FAIL\]' "$W/$t.out") [FAIL] lines; $(tail -1 "$W/$t.out")"
    else
        echo "$t: DOES NOT COMPILE against the unchanged tree: $(grep -m1 'error:' "$W/$t.cc.log" | sed 's/.*error: //')"
    fi
}
echo "=== R0555 tests-first against $B (tree $(git -C "$ROOT" rev-parse --short HEAD)) ==="
one test_clx_read aminds_machine_cores_switch "-DAM_CORES -DAM_CORES_SWITCH"
one test_clxseq   aminds_machine_cores_check  "-DAM_CORES -DAM_CORES_CHECK"
one test_marks    aminds_machine_cores        "-DAM_CORES"
one test_hold     aminds_machine_cores_switch "-DAM_CORES -DAM_CORES_SWITCH"
one test_pfull    aminds_machine_cores_check  "-DAM_CORES -DAM_CORES_CHECK"
one test_counters aminds_machine_cores        "-DAM_CORES"
