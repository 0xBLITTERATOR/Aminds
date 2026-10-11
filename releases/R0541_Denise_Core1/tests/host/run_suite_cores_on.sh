#!/usr/bin/env bash
#
# run_suite_cores_on.sh - R0541 (specs/denise_core1_host.md 6 (c); ADR-0080 D2.3, C4, C-C, N-11, R-HOST-STACK; RATIFIED by Francesco
# 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi.") - THE WHOLE FROZEN SUITE AGAINST THE ON MACHINE. A fresh build directory configured
# with -DAMINDS_MACHINE_CORES=ON (aminds_machine itself compiled with AM_CORES: the 5,060,736-byte machine), then:
#   (i)   the stack arithmetic, first: the largest frozen frame holds three machines (tests/machine/test_machine_timed_bus.c:286-288),
#         3 x 5,060,736 B = 15.2 MB; the run's limit is ulimit -s 65536 (64 MiB, 4.4 times it);
#   (ii)  the NEGATIVE CONTROL: test_machine_timed_bus and test_timing_master_clock (two machines in one frame, :718-719) under the default
#         8 MiB stack must CRASH - the expected consequence of the option's size, recorded, not a finding; if they do not crash, the machine
#         did not grow and the premise is wrong, which IS a finding (the script fails);
#   (iii) ctest, every frozen test (all but R0541's own cores_* tests, which the default build runs), under ulimit -s 65536: all PASS. No frozen test is skipped; the two sizeof(am_machine_t) pins of
#         tests/machine/test_disk_drive.c carry their ON figure under #ifdef AM_CORES (C-C); tests/machine/test_audio_sink.c's calloc'ed
#         machines (16-byte alignment against the type's 128) are formally undefined and harmless (N-11): recorded, not edited.
# Not part of verify (it builds a second tree and takes minutes). Usage: bash run_suite_cores_on.sh <build-dir outside the repository>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
D="${1:?build dir}"
echo "=== R0541 the frozen suite against the ON machine (AMINDS_MACHINE_CORES=ON) ==="
echo "  ulimit -s now: $(ulimit -s) KiB; the run's: 65536 KiB"
echo "  the largest frozen frame: 3 x 5,060,736 B = 15,182,208 B (15.2 MB, tests/machine/test_machine_timed_bus.c:286-288); 65,536 KiB = 67,108,864 B = 4.4 times it"
cmake -S "$ROOT" -B "$D" -DCMAKE_BUILD_TYPE=Release -DAMINDS_MACHINE_CORES=ON > "$D.configure.log" 2>&1 || { echo "  [FAIL] configure"; tail -5 "$D.configure.log"; exit 1; }
grep -q "aminds_machine with AM_CORES: ON" "$D.configure.log" || { echo "  [FAIL] the configure did not report aminds_machine with AM_CORES"; exit 1; }
cmake --build "$D" -j3 > "$D.build.log" 2>&1 || { echo "  [FAIL] build"; grep -E "error" "$D.build.log" | head -5; exit 1; }
grep -q "AM_CORES" "$D/CMakeFiles/test_machine_timed_bus.dir/flags.make" && echo "  [PASS] the frozen tests are compiled with AM_CORES (aminds_machine's PUBLIC definition reaches them)" \
    || { echo "  [FAIL] the frozen tests are not compiled with AM_CORES"; exit 1; }
rc=0
for t in test_machine_timed_bus test_timing_master_clock; do
    ( ulimit -s 8192; "$D/$t" > "$D.$t.8mib.log" 2>&1 ); r=$?
    if [ "$r" -ge 128 ]; then echo "  [PASS] negative control: $t under the default 8 MiB stack crashed (signal $((r - 128))) - the expected consequence of the ON machine's size, recorded"
    else echo "  [FAIL] negative control: $t under 8 MiB exited $r - the machine did not grow as the premise says (a finding)"; rc=1; fi
done
# the frozen suite: every test registered before R0541 (R0541's own tests, named cores_*, run in the default build and are not frozen)
( ulimit -s 65536; cd "$D" && ctest --output-on-failure -E '^cores_' > "$D.ctest.log" 2>&1 ); r=$?
tail -4 "$D.ctest.log" | sed 's/^/  /'
summary=$(grep -E "tests passed|tests failed" "$D.ctest.log" | tail -1)
if [ "$r" -eq 0 ]; then echo "  [PASS] ctest under ulimit -s 65536: ${summary}"
else echo "  [FAIL] ctest under ulimit -s 65536: ${summary}"; grep -E "\*\*\*Failed|\*\*\*Exception|Timeout" "$D.ctest.log" | head -20 | sed 's/^/    /'; rc=1; fi
[ "$rc" -eq 0 ] && echo "THE FROZEN SUITE PASSES AGAINST THE ON MACHINE" || echo "THE FROZEN SUITE AGAINST THE ON MACHINE: FAIL"
exit $rc
