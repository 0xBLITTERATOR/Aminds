#!/usr/bin/env bash
# R0540 Gate 1 - every passage docs/adr_0079.md and specs/reference_baseline.md quote from a ratified text, and every fact they state
# about the prototype's output, lives in the cited source and is present. (R0460's rule: "A quotation that does not grep is not a citation.")
# Matching is on FLATTENED text (newlines and runs of blanks -> one space). Repository texts are read from the base commit
# (3ad8061d: R0540 Gate 0's answers recorded), not the working tree, so a later Gate's edits cannot change what was read; emphasis markers
# (asterisks, backticks) are removed from BOTH sides ("plain" checks), because the ADR quotes ratified text without them. Gate 0's own
# checks are verify_quotes.sh (95). A missing commit fails closed.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$HERE/../.."
BASE_COMMIT=3ad8061d
FAIL=0; N=0
plain() { tr '\n\t' '  ' | tr -d '*`' | tr -s ' '; }
git -C "$ROOT" cat-file -e "$BASE_COMMIT^{commit}" 2>/dev/null || { echo "[FAIL] base commit $BASE_COMMIT not in this clone"; exit 2; }
# a quotation present in <path> at the base commit (emphasis removed from both sides)
checkr() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`')"
  if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | plain | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
# a quotation present in a file of this release's working tree
checkw() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`')"
  if plain < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
# a quotation present in <path> of a NAMED commit (the Reference-era HAL)
checkc() { N=$((N+1)); if git -C "$ROOT" show "$1:$2" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $1:$2: \"$3\""; else echo "  [FAIL] $1:$2 does NOT contain: \"$3\""; FAIL=1; fi; }
checkcn() { N=$((N+1)); if git -C "$ROOT" show "$1:$2" 2>/dev/null | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [FAIL] $1:$2 CONTAINS (claimed absent): \"$3\""; FAIL=1; else echo "  [PASS] $1:$2 does not contain \"$3\" (absent, as claimed)"; fi; }
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }

M=Aminds_Development_Manifest_v2.1.md
echo "=== Manifest v2.1 ==="
checkr $M "No cross-core wait inside a line. Every in-line dependency is inside the bus process, on one core, or is the schedule's one pipelined dependency, bus process → Denise."
checkr $M "no cross-core wait exists inside a line"
checkr $M "Denise composes the previous line, one line behind"
checkr $M "the barrier at its end is the machine's only synchronisation point"
checkr $M "- considered alternatives; - chosen solution; - technical consequences; - future implications."
checkr $M "At line start each process receives what it consumes from the previous barrier"

echo "=== ratified ADRs ==="
checkr docs/adr/0066-denise-process.md "On cores the bus process cannot wait for Denise inside a line"
checkr docs/adr/0066-denise-process.md "On cores the bus process cannot wait for Denise inside a line (§13.5, ADR-0063 D5), and such a step closes at least 577 records before any barrier: the record queue's depth must cover a maximal step's line ends, or records without entries must be compact (R-DN4's constraint)."
checkr docs/adr/0066-denise-process.md "the record queue's depth must cover a maximal step's line ends, or records without entries must be compact (R-DN4's constraint)"
checkr docs/adr/0066-denise-process.md "on cores its depth is the record queue's depth plus one, so that Denise never blocks on a full ring is a theorem: the bus delivers at every barrier before it waits on Denise (D4)"
checkr docs/adr/0066-denise-process.md "The k barriers of one boundary merge at one instant"
checkr docs/adr/0072-presentation-detached.md "A terminal full log"
checkr docs/adr/0072-presentation-detached.md "it is the shape Components on Cores must choose in place of E-PRES-FULL (Q4)"
checkr docs/adr/0072-presentation-detached.md "on cores it would be a wait, which §17.3 forbids"
checkr docs/adr/0074-secondary-core-release.md "No C, no bl, no blr, no call of any symbol outside smp_entry.S — from entry to the idle loop — in R0535."
checkr docs/adr/0074-secondary-core-release.md "Secondaries never print, never call uart0_* or am_pmu_rpi4_*, never clear .bss, never run mmu_enable, never sev"
checkr docs/adr/0074-secondary-core-release.md "chosen so Components on Cores starts from a size proven for a machine-running core (R-SMP-STACKSIZE: chosen, not derived)"
checkr docs/adr/0075-cross-core-barrier-instrument.md "Q1 (2026-10-10): C on a secondary waits for Components on Cores."
checkr docs/adr/0075-cross-core-barrier-instrument.md "a cell is two 64-byte lines, 128-byte aligned, and both lines belong to one (writer, reader) pair"
checkr docs/adr/0076-line-profile-and-e-lprof.md "retired when Denise's replay leaves the bus core, because the sites around bus_den_process then measure something else"
checkr docs/adr/0077-smp-substrate-go-no-go.md "Two points of his words the draft does not settle and the release's own Gate 1 must"
checkr docs/adr/0077-smp-substrate-go-no-go.md "(i) which statistic of T over the phase is \"a line T\" on a running parallel machine (the mean of the 5-second windows, as here, or a high quantile; the bar is the same 96,450); (ii) \"the milestone\" is read as Components on Cores"
checkr docs/adr/0077-smp-substrate-go-no-go.md "if the bar is not met, the milestone returns to Francesco."
checkr docs/adr/0077-smp-substrate-go-no-go.md "late == fields"
checkr docs/adr/0078-substrate-in-shipped-images.md "with a hash-image sitting of Francesco's that board_compare.sh passes"
checkr docs/adr/0078-substrate-in-shipped-images.md "a paced window hides a cost in the governor's wait"
checkr CLAUDE.md "equal over 17,702 fields"

echo "=== the release document (Francesco's answers, verbatim) ==="
checkw R0540_Cores_Allocation.md "R0540: Q1 a, Q2 sì, Q3 i, Q4 sì, Q5 a, Q6 sì, Q7 a, Q8 sì, Q9 sì, Q10 sì, Q11 Opus"
checkw R0540_Cores_Allocation.md "output does not change, only time"
checkw R0540_Cores_Allocation.md "a flag, not a stop"
checkw R0540_Cores_Allocation.md "Francesco's reading of Manifest 17.3: a wait at a line's start is a barrier, not a cross-core wait inside a line"

echo "=== the Reference: README, manifest, git facts ==="
checkr reference/README.md "Named commit: 8aa205e5"
checkr reference/MANIFEST.sha256 "f2baed22fe0abe1aaff01cb4c684766cf135f3b0908634099f10ecdbd9a3f655 corrections/R0530_level_latch.patch"
checkr reference/MANIFEST.sha256 "aa855b409326292868143fb2a74fe7fd5fb89d7991c93bc269fa921cde9ab06c corrections/R0531_last_sector.patch"
checkg "the HAL commit is an ancestor of HEAD" merge-base --is-ancestor 40be259d HEAD
checkg "the machine tree of 40be259d equals the named commit's (empty diff)" diff --quiet 8aa205e5 40be259d -- src/machine include/aminds

echo "=== what the Reference-era HAL prints (40be259d's source, read) ==="
H=src/hal/rpi4
checkc 40be259d $H/guest.c 'uart0_puts("[R0449 KS] t=");'
checkc 40be259d $H/guest.c 'uart0_puts(" ratio=");'
checkc 40be259d $H/guest.c 'uart0_puts(" max_step_cck=");'
checkc 40be259d $H/guest.c 'uart0_puts(" gen=");'
checkc 40be259d $H/main.c 'uart0_puts(" aw: fields=");'
checkc 40be259d $H/main.c 'uart0_puts(" late=");'
checkc 40be259d $H/main.c 'uart0_puts(" throttled=0x");'
checkc 40be259d $H/main.c 'uart0_puts(" temp_mC=");'
checkc 40be259d $H/main.c 'uart0_puts("=== Aminds IMAGE: ");'
checkcn 40be259d $H/main.c 'pmu: '
checkcn 40be259d $H/guest.c 'pmu: '
checkcn 40be259d $H/CMakeLists.txt 'AMINDS_SMP'
checkc 40be259d $H/CMakeLists.txt 'option(AMINDS_VSYNC_PROBE'
checkc 40be259d $H/CMakeLists.txt 'option(AMINDS_VSYNC_ALIGN'
checkc 40be259d $H/CMakeLists.txt 'set(AMINDS_DISK_IMAGE'
checkc 40be259d $H/CMakeLists.txt 'string(APPEND _img_cfg " disk=${AMINDS_DISK_IMAGE}")'

echo "=== the E-LPROF sweep (HEAD at the base commit): every file the deletion touches ==="
for f in src/machine/am_bus.c include/aminds/am_line_profile.h src/hal/rpi4/smp_lprof.c src/hal/rpi4/smp_lprof.h src/hal/rpi4/CMakeLists.txt \
         src/hal/rpi4/guest.c src/hal/rpi4/smp_bar.c src/hal/rpi4/smp_rpi4.c tests/check_line_profile.sh tests/check_smp_barrier.sh \
         tests/check_component_observation.sh tests/check_smp_flip.sh tools/check_rpi4_driver_syntax.sh; do
  N=$((N+1)); if git -C "$ROOT" show "$BASE_COMMIT:$f" 2>/dev/null | LC_ALL=C /bin/grep -a -q -E "AMINDS_LINE_PROFILE|AM_LINE_PROFILE|AM_LPROF|am_line_profile|smp_lprof"; then echo "  [PASS] $f names the line profile"; else echo "  [FAIL] $f does not name the line profile"; FAIL=1; fi
done
checkr CMakeLists.txt "add_test(NAME line_profile_check COMMAND bash \${CMAKE_SOURCE_DIR}/tests/check_line_profile.sh)"
checkr CMakeLists.txt "add_test(NAME line_profile_unit COMMAND bash \${CMAKE_SOURCE_DIR}/releases/R0537_Line_Profile/tests/host/run_unit_tests.sh)"
N=$((N+1)); if [ -z "$(git -C "$ROOT" grep -l -E 'AMINDS_LINE_PROFILE|AM_LINE_PROFILE|AM_LPROF|am_line_profile|smp_lprof' "$BASE_COMMIT" -- src include tests tools CMakeLists.txt | sed "s/^$BASE_COMMIT://" | LC_ALL=C sort | grep -v -x -F -f <(printf '%s\n' src/machine/am_bus.c include/aminds/am_line_profile.h src/hal/rpi4/smp_lprof.c src/hal/rpi4/smp_lprof.h src/hal/rpi4/CMakeLists.txt src/hal/rpi4/guest.c src/hal/rpi4/smp_bar.c src/hal/rpi4/smp_rpi4.c tests/check_line_profile.sh tests/check_smp_barrier.sh tests/check_component_observation.sh tests/check_smp_flip.sh tools/check_rpi4_driver_syntax.sh CMakeLists.txt))" ]; then echo "  [PASS] no other file of src include tests tools CMakeLists.txt names the line profile (the list of D6.1 is complete)"; else echo "  [FAIL] a further file names the line profile"; FAIL=1; fi

echo "=== this release's prototype and derivation outputs (working tree) ==="
checkw docs/prototype/proto_ref_result.txt "check R0530_level_latch ok"
checkw docs/prototype/proto_ref_result.txt "check R0531_last_sector ok"
checkw docs/prototype/proto_ref_result.txt "diff -r src/machine rc=0"
checkw docs/prototype/proto_ref_result.txt "diff -r include/aminds rc=0"
checkw docs/prototype/proto_ref_result.txt "file counts: 11 / 11; 17 / 17"
checkw docs/prototype/proto_ref_result.txt "-rwxrwxr-x 1 francesco francesco 874380"
checkw docs/prototype/proto_ref_result.txt "boot image check: 40 PASS, 0 FAIL"
checkw docs/prototype/proto_ref_result.txt "no pmu: field in the Reference-era HAL (count of 'pmu:' in src/hal/rpi4 of the tree): 0"
checkw docs/prototype/proto_ref_result.txt "no smp token: 0"
N=$((N+1)); if [ "$(grep -c 'a77e9aac219fdc2c26f7cb58830fb326850e5a38909f2880d630e5064cee15e5' "$REL/docs/prototype/proto_ref_result.txt")" -ge 3 ]; then echo "  [PASS] proto_ref_result.txt: the same sha256 for the first build and the second (3 or more lines)"; else echo "  [FAIL] the two builds' sha256 are not shown equal"; FAIL=1; fi
checkw docs/prototype/proto_ref_run1_git_apply_noop.txt "apply R0530_level_latch ok"
checkw docs/prototype/proto_ref_run1_git_apply_noop.txt "diff -r src/machine rc=1"
checkw docs/prototype/proto_ref_run1_git_apply_noop.txt "diff -r include/aminds rc=1"
N=$((N+1)); if [ "$(grep -cE '^[0-9]+(,[0-9]+)?[acd][0-9]+' "$REL/docs/prototype/proto_ref_run1_git_apply_noop.txt")" = 11 ]; then echo "  [PASS] proto_ref_run1_git_apply_noop.txt: 11 differing hunks"; else echo "  [FAIL] hunk count differs"; FAIL=1; fi
checkw docs/prototype/boot_check_reference_image.txt "the frozen binary still matches its recorded hash"
N=$((N+1)); if [ "$(grep -c '\[PASS\]' "$REL/docs/prototype/boot_check_reference_image.txt")" = 40 ] && [ "$(grep -c '\[FAIL\]' "$REL/docs/prototype/boot_check_reference_image.txt")" = 0 ]; then echo "  [PASS] boot_check_reference_image.txt: 40 PASS, 0 FAIL"; else echo "  [FAIL] boot check counts differ"; FAIL=1; fi
checkw docs/sources/class_table_select.out "solutions over all 65,536 words, no rotation pin: 448"
checkw docs/sources/class_table_select.out "rotation classes: 28"
checkw docs/sources/class_table_select.out "SELECTED (rule above): SSPSSPSSPSSPPPPP"
checkw docs/sources/class_table_select.out "check: balanced True, residues True, S count 8, longest S run 2, longest P run 5"

echo "=== arithmetic the ADR states ==="
N=$((N+1)); python3 -I - <<'PY' && echo "  [PASS] S-share break-evens 0.339 / 0.409; speedup example 0.889, T 107,167" || { echo "  [FAIL] arithmetic"; FAIL=1; }
a=(96450-81308)/(125938-81308); b=(96450-76059)/(125938-76059)
assert round(a,3)==0.339 and round(b,3)==0.409, (a,b)
assert round(80/90,3)==0.889 and int(100*96450/90+0.5)==107167
assert 8*16 == 128 and 6680*256 > 1.7e6   # record queue bytes: 1.71 MB
PY

echo
if [ "$FAIL" = 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME CHECKS FAILED ($N checks)"; exit 1; fi
