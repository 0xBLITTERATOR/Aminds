#!/usr/bin/env bash
# R0540 Gate 1 - every passage docs/adr_0079.md and specs/reference_baseline.md quote from a ratified text, and every fact they state
# about the prototype's output, lives in the cited source and is present. (R0460's rule: "A quotation that does not grep is not a citation.")
# Matching is on FLATTENED text (newlines and runs of blanks -> one space). Repository texts are read from the base commit
# (3ad8061d: R0540 Gate 0's answers recorded), not the working tree, so a later Gate's edits cannot change what was read; emphasis markers Revision 3 (Gate 2 attempt 2, BL-1): the paraphrase the ADR now cites is checked in the ADR itself and in the Gate 0 annotation, and the old paraphrase is checked ABSENT from the ADR (checkwn); the original check matched only the source sentence and so passed while the ADR misread it.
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
checkgn() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [FAIL] git $*: $d (it succeeded)"; FAIL=1; else echo "  [PASS] git $*: $d (differs, as claimed)"; fi; }
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }
# a phrase ABSENT from a file of this release's working tree (revision 3, BL-1: the old check matched only the source's own sentence and so passed while the ADR's paraphrase was not in the source)
checkwn() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`')"
  if plain < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [FAIL] $1 CONTAINS (claimed absent): \"$2\""; FAIL=1; else echo "  [PASS] $1 does not contain \"$2\" (absent, as claimed)"; fi; }
# a quotation present in a source file at the base commit with the comment-star prefixes of a C block comment removed
checkrc() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`')"
  if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | sed -E 's/^[[:space:]]*\*[[:space:]]?//' | plain | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }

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

echo "=== revision 2 (Gate 2 attempt 1: B1, B2, C1-C13, N1-N10): the code, ADR and capture facts the new text rests on ==="
# a quotation present on a given LINE of a file at the base commit (the line number is part of the citation)
checkl() { N=$((N+1)); if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | sed -n "${2}p" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $1:$2: \"$3\""; else echo "  [FAIL] $1:$2 does NOT hold: \"$3\""; FAIL=1; fi; }
# B1: ring_w, ring_r, the counters and the flag are contiguous in am_denise_t, ring_r is the bus's word
checkr include/aminds/am_denise.h "unsigned ring_w; /* rows produced, free-running: written only by the replay */ unsigned ring_r; /* rows released, free-running: the bus's read index (its single owner, A1.D2 (a)); written only by the release function, which only am_bus.c calls */ uint64_t rows_produced, rows_dropped; uint8_t ring_overflow;"
checkl include/aminds/am_denise.h 112 "unsigned ring_w;"
checkl include/aminds/am_denise.h 113 "unsigned ring_r;"
checkl include/aminds/am_denise.h 116 "uint8_t ring_overflow;"
checkr docs/adr/0066-denise-process.md 'ring_r placed in am_bus_t, as Paula'"'"'s paula_ring_r is'
checkr docs/adr/0066-denise-process.md "where a counter lives across cores is Components on Cores' decision with the ring's ordering (R-DN4, Register)"
# B2 / C1: the order inside enter_one_cck (close, open, chipset tick, hpos-0 delivery), the Paula guard, the deferred shape, the refusal
checkl src/machine/am_bus.c 119 "bus_den_close(bus);"
checkl src/machine/am_bus.c 120 "bus_den_open(bus, 0u);"
checkl src/machine/am_bus.c 123 "status = am_chipset_tick(bus->chipset, bus->timing, storage);"
checkl src/machine/am_bus.c 211 "am_bus_deliver_rows(bus);"
checkl src/machine/am_bus.c 1232 "static void bus_den_open(am_bus_t *bus, uint8_t first_hpos)"
checkl src/machine/am_bus.c 1274 "if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }"
checkl src/machine/am_bus.c 1310 "if (bus != NULL && bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;"
checkl src/machine/am_bus.c 1334 "bus_pa_through(bus, rec->serial, 1);"
checkl src/machine/am_bus.c 1479 "bus_pres_push_row(bus, &line)"
checkr src/machine/am_bus.c "bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u"
checkr src/machine/am_bus.c "if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;"
checkr docs/adr/0063-scanline-barrier-and-merge.md "the barrier is the first step boundary at or after that point"
checkr docs/adr/0063-scanline-barrier-and-merge.md "a wait at the barrier, not inside a line"
checkr docs/adr/0066-denise-process.md "at its hpos 0 hook and at every barrier the bus delivers, in serial order, every row Denise has produced and not yet delivered"
checkr docs/adr/0066-denise-process.md "on cores it goes out at the first hook or barrier after Denise produced it"
checkr docs/adr/0066-denise-process.md "every capacity failure is permanent"
checkr docs/adr/0066-denise-process.md "a ratified reading, not an audit result"
checkr docs/adr/0066-denise-process.md "No hardware bound exists: with BLTPRI set a blit denies the 68000 every slot for its span"
checkr docs/adr/0066-denise-process.md "measured 229 of 4,095"
checkr docs/adr/0066-denise-process.md "at least 577–1,155 line ends in one step"
checkr docs/adr/0072-presentation-detached.md "One step closes up to 229 lines on State of the Art"
checkr docs/adr/0072-presentation-detached.md "512 is the next power of two above twice the peak measured on the acceptance set (229 rows"
# C6: LTO on the board, and the project's own record of it
checkr src/hal/rpi4/CMakeLists.txt "add_compile_options(-O3 -mcpu=cortex-a72 -flto)"
checkl src/hal/rpi4/CMakeLists.txt 690 "the link inlines uart0.c into the probe"
# C7 / N7: the governor's deadline is cumulative from gov_prime
checkr src/hal/rpi4/main.c "return g_gov.t0 + ((cck_now - g_gov.cck0)"
# N2: a member of R-REF-APPLY's trigger already exists
checkr tests/check_reference_frozen.sh "git apply --check"
# C8: the 50 Hz setting is the card's config.txt, identical at 40be259d and the base; 40be259d is the last commit whose machine tree is the named one
checkgn "config.txt differs between the named commit and 40be259d (the 50 Hz lines were added there)" diff --quiet 8aa205e5 40be259d -- src/hal/rpi4/config.txt
checkg "config.txt is identical at 40be259d and at the base commit" diff --quiet 40be259d $BASE_COMMIT -- src/hal/rpi4/config.txt
checkgn "the first commit after 40be259d on the first-parent line (R0517's freeze, 9e39f9f7) changes the machine tree" diff --quiet 8aa205e5 9e39f9f7 -- src/machine include/aminds
checkg "9e39f9f7 is the first-parent successor of 40be259d" merge-base --is-ancestor 40be259d 9e39f9f7
# C3: the DDI excerpt of this revision
checkw docs/sources/ddi0487_md_d14_3_cpu_cycles_wfe.txt "The counter increments on every cycle when the PE is not in WFI or WFE state."
checkw docs/sources/ddi0487_md_d14_3_cpu_cycles_wfe.txt "If FEAT_PMUv3p9 is implemented, then the counter does not count."
checkw docs/sources/ddi0487_md_d14_3_cpu_cycles_wfe.txt "Otherwise, it is IMPLEMENTATION SPECIFIC whether the counter counts."
checkw docs/sources/ddi0487_md_d14_3_cpu_cycles_wfe.txt "any boundary condition effects that apply to an event counter counting the CPU_CYCLES event should apply in the same way to the cycle counter PMCCNTR_EL0"
checkr releases/R0536_Barrier_Instrument/docs/gate0_research.md "an ISB-bracketed PMCCNTR_EL0 read"
# the review that this revision answers
checkw docs/gate2_review_attempt1.md "**FAIL**, attempt 1."
checkw docs/gate2_review_attempt1.md "CPU_CYCLES"

# ---- revision 3 (Gate 2 attempt 2) ----
echo "=== revision 3: BL-1 (the corrected paraphrase is the source's own words, in the source AND in the ADR AND in the annotation; the old paraphrase is absent from the ADR) ==="
checkr docs/adr/0066-denise-process.md "at least 577–1,155 line ends in one step, more under display and other DMA"
checkr docs/adr/0066-denise-process.md "No hardware bound exists"
checkw docs/adr_0079.md "at least 577–1,155 line ends in one step, more under display and other DMA"
checkw docs/adr_0079.md "no hardware bound exists"
checkwn docs/adr_0079.md "at most 1,155"
checkwn docs/adr_0079.md "up to 1,155 lines"
checkwn docs/adr_0079.md "an upper bound of 1,155 is"
checkw docs/gate0_research.md "at least 577–1,155 line ends in one step, more under display and other DMA"
checkw docs/gate0_research.md "1,155 is a floor (four slots a word), not a ceiling"
echo "=== revision 3: C-A (the accumulators' lock), N-1 ==="
checkr docs/adr/0066-denise-process.md "The accumulators have three writers"
checkr docs/adr/0066-denise-process.md "three short critical sections under one lock, with no waiting inside or outside them"
checkr docs/adr/0066-denise-process.md "A reset-only record is processed synchronously at am_machine_reset on the host"
checkl src/machine/am_denise.c 2208 "uint16_t am_denise_take_merge(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])"
checkl src/machine/am_machine.c 320 "pre = am_denise_take_merge(&machine->denise, upto, keys);"
checkl src/machine/am_bus.c 1236 "if (bus->den_n_pending != 0u && next == bus->den_pending) {"
checkl src/machine/am_bus.c 1241 "return;"
checkr docs/adr/0067-paula-output.md "the machine reset between barriers"
checkr docs/adr/0067-paula-output.md "(iii) the audio sink's attach and detach"
checkr docs/adr/0067-paula-output.md "(iv) the end of am_machine_reset"
checkr docs/adr/0067-paula-output.md "the exporter must re-partition samples by stamp (R-PA1) and the board's queue misses up to four pairs at its field sample"
echo "=== revision 3: C-B (Paula keeps the serial schedule whole; the gate) ==="
checkl src/machine/am_machine.c 348 "if (!machine->bus.den_defer && !machine_paula_idle(machine)) {"
checkrc src/machine/am_machine.c "so every tap's sample reaches the sink by the end of the step that executed the tap - the Reference's timing, which the exporter's field partition (refexport.c) and the board's per-field audio controller (ADR-0056 A3.5) both rest on"
checkr docs/adr/0067-paula-output.md "(ii) the end of every am_machine_step"
checkw docs/adr_0079.md "the gate at am_machine.c:348"
echo "=== revision 3: N-12 (the DDI cut sits in the permitted-inaccuracy text) ==="
checkw docs/sources/ddi0487_md_d14_3_cpu_cycles_wfe.txt "However, this is not required."
echo "=== revision 3: the review this revision answers ==="
checkw docs/gate2_review_attempt2.md "**FAIL, attempt 2**"
checkw docs/gate2_review_attempt2.md "BL-1"
checkr releases/R0536_Barrier_Instrument/R0536_Barrier_Instrument.md "R-BAR-ISAR and R-BAR-LOSTWAKE CLOSED"

echo "=== revision 3.1: the conditions of Gate 2 attempt 3 (C3-1 to C3-5, N3-1, N3-2, N3-8, N3-9) ==="
checkw docs/gate2_review_attempt3.md "PASS WITH CONDITIONS"
# C3-1: what the page Francesco answered from said, and did not say
checkw docs/q_domande.md "nessuna attesa tra core dentro una riga"
checkw docs/q_domande.md "io la leggo così, per l'ADR-0072 invece sarebbe (ii)"
checkwn docs/q_domande.md "barrier"
checkr docs/adr/0072-presentation-detached.md "on cores it would be a wait, which §17.3 forbids"
checkw docs/adr_0079.md 'It did not use the word "barrier"'
checkw docs/adr_0079.md "Nothing here presumes that your earlier answer stands or falls"
checkwn docs/adr_0079.md "I described the wait at the next line's start as"
checkwn docs/a_q_domande.md "ti avevo descritto l'attesa"
checkw docs/a_q_domande.md 'Non usava la parola "barrier"'
# C3-2: (ii) keeps the deadline machinery on the other waits
checkw docs/adr_0079.md "but the deadline machinery stays"
checkwn docs/adr_0079.md "no second synchronisation point and no deadline machinery"
checkw docs/adr_0079.md "the only option designed here under which a legal program is not refused for want of queue capacity"
checkw docs/a_q_domande.md "ma i limiti di tempo restano"
# C3-3: the Reference is the machine tree and headers, not the HAL
checkr reference/README.md "the machine tree (src/machine) and its headers (include/aminds)"
checkr reference/README.md "and nothing else"
checkwn docs/adr_0079.md "so the baseline stops being the Reference"
checkw docs/adr_0079.md "the only option that gives a speedup on every title"
checkw docs/adr_0079.md "a labelled upper bound where the Reference is paced"
checkw docs/a_q_domande.md "un limite superiore etichettato dove il Reference è frenato"
checkw docs/a_q_domande.md "Se quel rapporto lo vuoi, la (c) è la risposta giusta e la (a) no"
# C3-4: what depends on A-Q2 (i)
checkw docs/adr_0079.md "Answer A-Q2 first"
checkw docs/adr_0079.md "What depends on A-Q2 (i), and what happens otherwise"
checkw docs/a_q_domande.md "Rispondi prima ad A-Q2"
# C3-5: the labels of the Amends rows
checkw docs/adr_0079.md "[Annotated by ADR-0079 (R0540), RATIFIED by Francesco <date>"
# N3-1, N3-2: both den_defer gates, and the reset's second bus_den_open
checkw docs/adr_0079.md "Point (i) is gated at am_bus.c:1274"
checkw docs/adr_0079.md "(am_bus.c:1387, bus_den_open(bus, 1u);)"
checkl src/machine/am_bus.c 1387 "bus_den_open(bus, 1u);"
checkl src/machine/am_bus.c 1384 "void am_bus_den_machine_reset_end(am_bus_t *bus)"
checkw R0540_Cores_Allocation.md "PASS WITH CONDITIONS"

echo "=== arithmetic the ADR states ==="
N=$((N+1)); python3 -I - <<'PY' && echo "  [PASS] S-share break-evens 0.339 / 0.409; speedup example 0.889, T 107,167; queue and tolerance arithmetic of revision 2" || { echo "  [FAIL] arithmetic"; FAIL=1; }
a=(96450-81308)/(125938-81308); b=(96450-76059)/(125938-76059)
assert round(a,3)==0.339 and round(b,3)==0.409, (a,b)
assert round(80/90,3)==0.889 and int(100*96450/90+0.5)==107167
assert 8*16 == 128 and 6680*256 > 1.7e6   # record queue bytes: 1.71 MB
assert 256-229 == 27 and round(27/229*100) == 12                 # C11: records of room over the measured peak
assert 6680*512 == 3420160 and 3680*513 == 1887840               # the 512-deep alternative
assert 6680*4096 == 27361280 and 3680*4097 == 15076960           # the 4,095-deep alternative
assert round(125938*0.063,1) == 7934.1 and round(76431*0.063) == 4815   # C10: 6.3 % of S and of T
assert 2*96450-125938 == 66962                                   # N7: the too-fast-P threshold
PY

echo
if [ "$FAIL" = 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME CHECKS FAILED ($N checks)"; exit 1; fi
