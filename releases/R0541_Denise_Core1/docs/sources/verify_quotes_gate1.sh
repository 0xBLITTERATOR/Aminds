#!/usr/bin/env bash
# R0541 Gate 1 - every passage docs/adr_0080.md and specs/denise_core1_host.md quote from a ratified text or from the code, and every fact they
# state about the prototypes' output, lives in the cited source and is present (R0460's rule: "A quotation that does not grep is not a citation.").
# Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one space; emphasis markers - asterisks and backticks - removed from BOTH
# sides for the ratified texts, which the ADR quotes without them). Repository texts are read from the BASE COMMIT (8763cebe), not the working
# tree, so a later Gate's edits cannot change what was read; a missing commit fails closed. Gate 0's own checks are verify_quotes.sh (114).
#   checkr  a passage of the repository at the base commit (emphasis removed from both sides)
#   checkc  a line of code at the base commit (exact, flattened)
#   checkw  a passage present in a file of THIS release's working tree (the ADR, the spec, the prototype outputs)
#   checkn  a phrase ABSENT from a file of this release's working tree (an old claim withdrawn)
#   checkg  a git fact
#   checkq  [revision 2] a count computed from a repository file at the base commit (golden manifests)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
REL="$HERE/../.."
BASE_COMMIT=8763cebe
FAIL=0; N=0
plain() { tr '\n\t' '  ' | tr -d '*`' | tr -s ' '; }
git -C "$ROOT" cat-file -e "$BASE_COMMIT^{commit}" 2>/dev/null || { echo "[FAIL] base commit $BASE_COMMIT not in this clone"; exit 2; }
checkr() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`' | tr -s ' ')"
  if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | plain | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkc() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -s ' ')"; if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkw() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`' | tr -s ' ')"
  if plain < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkn() { N=$((N+1)); local n; n="$(printf '%s' "$2" | tr -d '*`' | tr -s ' ')"
  if plain < "$REL/$1" | LC_ALL=C /bin/grep -a -q -F -- "$n"; then echo "  [FAIL] $1 CONTAINS (claimed absent): \"$2\""; FAIL=1; else echo "  [PASS] $1 does not contain \"$2\" (absent, as claimed)"; fi; }
checkq() { N=$((N+1)); local got; got="$(git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | awk "$2" | wc -l | tr -d " ")"; if [ "$got" = "$3" ]; then echo "  [PASS] $1: $4 = $got"; else echo "  [FAIL] $1: $4 = $got, expected $3"; FAIL=1; fi; }
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }

echo "=== git facts ==="
checkg "src include tools tests CMakeLists.txt docs/adr reference are unchanged between Gate 0's base 59c8fe54 and this Gate's base" diff --quiet 59c8fe54 "$BASE_COMMIT" -- src include tools tests CMakeLists.txt docs/adr reference

echo "=== ADR-0079 (ratified), read at the base ==="
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
checkr $A79 "Every cell shared between cores has one writer, one named reader set and a stated ordering"
checkr $A79 "Denise's private image shares no 64-byte cache line with any word the bus writes"
checkr $A79 "Queue ordering is expressed with C11 atomics in \`src/machine\`, not ARM barriers"
checkr $A79 "**Core 0's own waits on a worker are spins, not \`WFE\`, in tripwire images (D5.2) and in the shipped image alike**"
checkr $A79 "The form is **per progress, never per step**: the deadline restarts whenever the awaited cursor advances, and expires only after a time Δ with no advance."
checkr $A79 "**Any item unmet after one revision returns Q3 to Francesco before R0541's Gate 3**"
checkr $A79 "**A \`FATAL\` on a legal program in R0541's host proof, or in any sitting, returns Q3 to Francesco too - it is not a repeat**"
checkr $A79 "at least 1,155 lines, a test size and not a bound"
checkr $A79 "**The depth is a bound, not a promise**"
checkr $A79 "no finite depth meets every legal program"
checkr $A79 "256 leaves 27 records (12 %) above the peak"
checkr $A79 "this ADR keeps ADR-0066 D4 as written"
checkr $A79 "the lock and the accumulators sit **in a cell of their own, outside Denise's private image**"
checkr $A79 "ADR-0080 **must not** place the wait after the chipset's tick or inside the row delivery"
checkr $A79 "**R0541 deletes it whole.**"
checkr $A79 "R0541's first Gate 3 commit deletes E-LPROF and nothing else, and its default images are byte-identical"
checkr $A79 "The hash image carries no class control (D5.1): its worker is always P"
checkr $A79 "ADR-0080 separates Denise's deferral from Paula's end-of-step processing, so the latter is not dropped."
checkr $A79 "**The timer (\`CNTPCT_EL0\`) and the print belong to the HAL**"
checkr $A79 "**R-Q3-RETURN**"
checkr $A79 "Lifting the refusal is *Components on Cores*' (Q2), with a hash-image sitting of Francesco's that \`board_compare.sh\` passes"

echo "=== ADR-0066 / 0069 / 0070 / 0072 / 0063 / 0075 (ratified), read at the base ==="
checkr docs/adr/0066-denise-process.md "on cores \`on_frame\` is the bus's wrap and the field's rows reach the sink at the following hooks and barriers, stamped"
checkr docs/adr/0066-denise-process.md "the cores clause (\`on_frame\` from the wrap on cores, the late-row consumer's closure) is deferred to *Components on Cores* (R-SK7-CORES)"
checkr docs/adr/0066-denise-process.md "**three writers**"
checkr docs/adr/0066-denise-process.md "every capacity failure is permanent"
checkr docs/adr/0066-denise-process.md "No hardware bound exists"
checkr docs/adr/0070-board-hash-against-host-run.md "\`[BH] <index> <frame> <first serial> <barriers> <bi_count> <bi_digest> <bk_count> <drops> <fold> <check>\`"
checkr docs/adr/0075-cross-core-barrier-instrument.md "a cell is two 64-byte lines, 128-byte aligned"

echo "=== Manifest v2.1 ==="
checkr Aminds_Development_Manifest_v2.1.md "**No cross-core wait inside a line.** Every in-line dependency is inside the bus process, on one core"

echo "=== the code at the base (exact lines the ADR/SPEC rest on) ==="
checkc src/machine/am_bus.c "if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }"
checkc src/machine/am_bus.c "if (bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) {"
checkc src/machine/am_bus.c "slot->flags = (uint8_t)(slot->flags | AM_PRES_F_END_OF_FIELD);"
checkc src/machine/am_bus.c "if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {"
checkc src/machine/am_bus.c "bus_den_open(bus, 1u);   /* (frame, vpos) after am_timing_reset; first executed clock 1 */"
checkc src/machine/am_bus.c "if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;"
checkc src/machine/am_bus.c "am_bus_deliver_rows(bus);" 
checkc src/machine/am_bus.c "if (bus == NULL || log == NULL || !bus->initialized || bus->pres != NULL || bus->den_defer) {"
checkc src/machine/am_bus.c "if (bus != NULL && bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;   /* R0528 (ADR-0072 D3, R-PRES-DEFER)"
checkc src/machine/am_bus.c "while (log->smp_r != log->smp_w) {"
checkc src/machine/am_bus.c "while (log->row_r != log->row_w) {"
checkc src/machine/am_bus.c "am_bus_present(bus);"
checkc src/machine/am_bus.c "if (rec->reset_only) am_denise_process_reset_only(bus->denise, rec);"
checkc src/machine/am_machine.c "if (!machine->bus.den_defer && !machine_paula_idle(machine)) {"
checkc src/machine/am_machine.c "am_bus_deliver_rows(&machine->bus);   /* the bus delivers at every boundary (ADR-0066 D3 as amended) */"
checkc src/machine/am_machine.c "am_bus_present(&machine->bus);"
checkc src/machine/am_machine.c "am_bus_den_wait(&machine->bus, upto);"
checkc src/machine/am_machine.c "uint64_t upto = (s_first + k) - 2u;   /* S+k-2 */"
checkc src/machine/am_machine.c "machine->den_closed, (unsigned)(sizeof machine->den_closed / sizeof machine->den_closed[0]));"
checkc src/machine/am_denise.c "if (rec->reset_only) { am_denise_process_reset_only(den, rec); return AM_OK; }"
checkc src/machine/am_denise.c "if (den->ring_w - den->ring_r >= AM_DEN_RING) {"
checkc src/machine/am_denise.c "den->replayed_serial = rec->serial;"
checkc src/machine/am_denise.c "static void den_fold(am_denise_t *den, uint64_t serial)"
checkc src/machine/am_denise.c "uint16_t am_denise_take_merge(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])"
checkc src/machine/am_denise.c "rec->closed = 0u; rec->reset_only = 0u; rec->n = 0u;"
checkc include/aminds/am_denise.h "_Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u"
checkc include/aminds/am_denise.h "uint8_t  reset_only;"
checkc include/aminds/am_denise.h "uint16_t n;            /* entries, in append (= key) order               */"
checkc src/hal/rpi4/guest.c "ks_put_hex(m->denise.colour[0], 4);"
checkc src/hal/rpi4/CMakeLists.txt "-nostdlib"
checkc src/hal/rpi4/CMakeLists.txt "add_compile_options(-O3 -mcpu=cortex-a72 -flto)"
checkc tools/refexport/refexport.c "if (l->flags & 1u) vpos = 0u;"
checkc tools/refexport/refexport.c "static void on_frame(void *ctx) { ((rx_state_t *)ctx)->field_done = 1; }"
checkc tools/refexport/refexport.c "(void)am_machine_present_start(&s->m, &g_plog);"
checkc tools/refexport/refexport.c "if (am_machine_line_advance(&s->m, &s->line) != AM_OK)"
checkc releases/R0528_Presentation/tests/host/synth_rom.h "static void rom_run_b(unsigned char *rom)"
checkc releases/R0528_Presentation/tests/host/diff_titles.sh "state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;;"

echo "=== this release's own records (the prototypes' outputs and the ADR's statements of them) ==="
P=docs/prototype
checkw $P/p_fa.out "mode=serial-logged rom=run_b fields_closed=12 steps=151357 on_line=3744 on_frame=12 rowchain=e010e31a398619ac"
checkw $P/p_fa.out "mode=cores-like rom=run_b fields_closed=12 steps=151357 on_line=3744 on_frame=3 rowchain=e010e31a398619ac"
checkw $P/p_fa.out "on_frame fired at steps: 15725(fc=1) 62009(fc=4) 123026(fc=10)"
checkw $P/p_fa.out "mode=serial-logged rom=parked fields_closed=12 steps=169968 on_line=3744 on_frame=12 rowchain=e010e31a398619ac"
checkw $P/p_fa.out "mode=cores-like rom=parked fields_closed=12 steps=169968 on_line=3744 on_frame=2 rowchain=e010e31a398619ac"
checkw $P/p_fa.out "on_frame fired at steps: 42483(fc=3) 113307(fc=8)"
checkw $P/p_fa.out "# (2) PROTOTYPE of O1"
checkw $P/p_fa.out "88030(fc=7) 88030(fc=7)"
checkw $P/p_fa.out "# (3) same prototype; the cores-like driver waits ONLY for the serial of the last wrap record"
checkw $P/fd_proto.out "== linkflag == link: FAILED undefined reference to \`__aarch64_swp4_acq'"
checkw $P/fd_proto.out "== attr_linkflag == link: FAILED undefined reference to \`__aarch64_swp4_acq'"
checkw $P/fd_proto.out "== attr == link: FAILED undefined reference to \`__aarch64_swp4_acq'"
checkw $P/fd_proto.out "== unitflag == link: FAILED undefined reference to \`__aarch64_swp4_acq'"
checkw $P/fd_proto.out "== all TUs compiled with -mno-outline-atomics (and linked with it) == link: ok"
checkw $P/fd_proto.out "== LTO: only the CALLER's unit compiled with the flag == link: ok"
checkw $P/fd_proto.out "== pet (no RMW; single unit) == link: ok"
checkw $P/wake.out "real: 2000000 rounds, payload mismatches 0"
checkw $P/wake.out "mutant: 2000000 rounds, payload mismatches 0"
checkw docs/sources/arithmetic.out "Delta / p99 replay = 1487 x; allowing a clock throttled to 600 MHz (x2.51) and a cold restart (x4): 148 x"
checkw docs/sources/arithmetic.out "a 585-line step with Denise replaying nothing during it: at least 330 line-start waits of the full-queue kind"
checkw docs/sources/arithmetic.out "a 1155-line step with Denise replaying nothing during it: at least 900 line-start waits of the full-queue kind"
checkw docs/sources/arithmetic.out "memory: records 1710080 B; ring 257 rows = 945760 B; ring 512 rows = 1884160 B"
checkw docs/sources/layout_offsets.out "denise starts at 1324496 (mod 64 = 16, mod 128 = 80)"
checkw docs/sources/atomics_codegen.out "undefined reference to \`__aarch64_swp4_acq'"

echo "=== the ADR and the spec state what the records say ==="
checkw docs/adr_0080.md "calls \`on_frame\` 3 times of 12"
checkw docs/adr_0080.md "**all fail to link**"
checkw docs/adr_0080.md "the compile option is \`-mno-outline-atomics\`, applied to every translation unit of the board image and to the link line"
checkw docs/adr_0080.md "Delta = 100 ms = 5,400,000 ticks = 150,714,000 cycles; Delta_lock = 1 ms = 54,000 ticks"
checkw docs/adr_0080.md "R0541: Q1 S1, Q2 O1, Q3 a, Q4 a, Q5 sì, Q6 Opus."
checkw docs/adr_0080.md "**Gates 2 and 3 run on Opus"
checkw docs/adr_0080.md "twenty-five mutants"
checkw specs/denise_core1_host.md "e010e31a398619ac"
checkw specs/denise_core1_host.md "**Gates 2 and 3 on Opus, Gates 0, 1, 4, 5 on Sonnet**"
checkw specs/denise_core1_host.md "The first Gate 3 commit deletes E-LPROF and nothing else"
# every A-Q1 addition is present: (i) .. (xl) (revision 2: xxx-xl)
for r in i ii iii iv v vi vii viii ix x xi xii xiii xiv xv xvi xvii xviii xix xx xxi xxii xxiii xxiv xxv xxvi xxvii xxviii xxix xxx xxxi xxxii xxxiii xxxiv xxxv xxxvi xxxvii xxxviii xxxix xl; do checkw docs/adr_0080.md "- **($r)**"; done
# every mutant row 1..25 is present in D13 (revision 2: 23-25)
for k in $(seq 1 25); do checkw docs/adr_0080.md "| $k "; done
# claims withdrawn
checkn docs/adr_0080.md "P holds \`pub\`, \`mode\` and \`epoch\`"

echo "=== REVISION 2 (Gate 2 attempt 1): the exporter, the golden manifests, the code the review cites, the new records ==="
# the exporter closes its field AFTER the step (B1)
checkc tools/refexport/refexport.c "int      field_done;           /* set by on_frame                       */"
checkc tools/refexport/refexport.c "if (s->field_done) {"
checkc tools/refexport/refexport.c "snprintf(line, sizeof line, \"F %u %016llx %016llx %u %u %d\\n\", (unsigned)s->field, (unsigned long long)s->frame_hash, (unsigned long long)s->audio_hash, (unsigned)s->audio_samples, (unsigned)s->frame_lines, same);"
checkc tools/refexport/refexport.c "rx_pending = 1;"
checkr docs/adr/0066-denise-process.md "the frame hash and the rows file of a consumer that may receive rows after the wrap (cores) close when a row of a later field arrives in serial order"
# the golden manifests: the Oracle's own per-field line counts (C8 Family A)
checkq golden/state_of_the_art/manifest.txt '$1=="F" && $6!=312 && $6!=313' 3916 "State of the Art F lines with frame_lines not 312 or 313"
checkq golden/state_of_the_art/manifest.txt '$1=="F"' 12800 "State of the Art F lines"
checkq golden/capricorn_one/manifest.txt '$1=="F" && $6!=312 && $6!=313' 0 "Capricorn One F lines with frame_lines not 312 or 313"
checkq golden/workbench_13/manifest.txt '$1=="F" && $6!=312 && $6!=313' 0 "Workbench 1.3 F lines with frame_lines not 312 or 313"
# C2: the present_window and shutdown code
checkc src/machine/am_bus.c "if (log->draining || log->row_w != log->row_r) return AM_ERROR_INVALID_ARGUMENT;"
checkc src/machine/am_bus.c "if (log->win_pers != 0u) {                        /* a range is declared (A1.D1) */"
checkc src/machine/am_machine.c "(void)am_drive_flush(&machine->drive);"
checkc src/machine/am_machine.c "machine->initialized = 0;"
checkc include/aminds/am_present.h "#define AM_PRES_ROWS            512u"
# C4: the frames on the stack
checkc tests/machine/test_machine_timed_bus.c "am_machine_t once = {0};"
checkc tests/machine/test_machine_timed_bus.c "am_machine_t twice = {0};"
checkc tests/machine/test_timing_master_clock.c "am_machine_t ntsc = {0};"
# C5: run B is the largest BLTSIZE
checkc releases/R0528_Presentation/tests/host/synth_rom.h "rom_nasty_blit(&a, 0x0000u);                               /* 1024 x 64 words: about 1.85 fields */"
# the review and its evidence
checkw docs/gate2_review_attempt1.md "**FAIL**, on one BLOCKING finding."
checkw docs/gate2_review_attempt1.md "serial logged | 789 lines, \`865059faef2340a2\`"
checkw docs/gate2_attempt1_evidence/out_o1w_cores_run_b.txt "F 5 step=88030 hash=7029051091333c33 lines=624"
checkw docs/gate2_attempt1_evidence/out_o1all_cores_run_b.txt "F 5 step=88030 hash=865059faef2340a2 lines=789"
checkw docs/gate2_attempt1_evidence/out_base_serial_run_b.txt "F 6 step=94697 hash=5a2f0dec5ff9279a lines=147"
# P-FA rev 2 (this revision's run)
P=docs/prototype
checkw $P/p_fa_rev2.out "# rom=run_b: WRAP_ALL F lines IDENTICAL to the serial logged schedule's"
checkw $P/p_fa_rev2.out "# rom=run_b: WRAP_ONLY F lines DIFFER from the serial logged schedule's"
checkw $P/p_fa_rev2.out "# rom=parked: WRAP_ALL F lines IDENTICAL to the serial logged schedule's"
checkw $P/p_fa_rev2.out "mode=cores-like(wrap-only) rom=run_b F_lines=11 total=1d8b2731da98074a"
checkw $P/p_fa_rev2.out "mode=cores-like rom=run_b F_lines=11 total=743b9096bde2dc90"
checkw $P/p_fa_rev2.out "F 5 step=88030 hash=7029051091333c33 lines=624"
checkw $P/p_fa_rev2.out "F 5 step=88030 hash=865059faef2340a2 lines=789"
checkw $P/p_fa_rev2.out "F 1 step=28022 hash=cf24218eaee3e306 lines=390"
checkw $P/p_fa_rev2.out "# run S: WRAP_ALL F lines IDENTICAL to the serial logged schedule's"
checkw $P/p_fa_rev2.out "# run S: WRAP_ONLY F lines DIFFER from the serial logged schedule's (390/234 become 312/312)"
checkw $P/p_fa_rev2.out "is reproduced byte for byte"
# P-STEP, P-REPLAYTIME, P-HOSTCLOCK
checkw $P/p_step.out "run_b fields=20 steps=264675 max_lines_in_one_step=585 at_step=88030"
checkw $P/p_step.out "abcd fields=20 steps=232944 max_lines_in_one_step=1170 at_step=28022"
checkw $P/p_step.out "abcd_bpl fields=20 steps=228728 max_lines_in_one_step=1263 at_step=28028"
checkw $P/p_replaytime.out "replay: n=12480 mean=578 ns p50=583 p99=667 p99.99=11625 max=23541 ns; take_merge: n=11878 max=84 ns"
checkw $P/p_replaytime.out "replay: n=12480 mean=5525 ns p50=6833 p99=7500 p99.99=26125 max=29500 ns; take_merge: n=11218 max=125 ns"
checkw $P/p_hostclock.out "worker CPU clock advanced 199 ms (two busy threads share CPU 1)"
checkw $P/wake.out "real: 2000000 rounds, payload mismatches 0, 0.02 s"
checkw $P/wake.out "mutant: 2000000 rounds, payload mismatches 0, 0.17 s"
# the ADR and the spec state what revision 2 decided
checkw docs/adr_0080.md "## Revision log"
checkw docs/adr_0080.md "revision 2 (R0541 Gate 1 revision after Gate 2 attempt 1"
checkw docs/adr_0080.md "waits (\`WAIT_WRAP\`, the deadline name \`wrap\`) for \`replayed_serial >= closed_through\`, where \`closed_through = den_serial - 1\`"
checkw docs/adr_0080.md "*Why the wrap record alone is wrong*"
checkw docs/adr_0080.md "**3,916 of *State of the Art*'s 12,800 F lines with \`frame_lines\` other than 312 or 313**"
checkw docs/adr_0080.md "624 / 312 (\`7029051091333c33\`), total \`1d8b2731da98074a\` against \`743b9096bde2dc90\`"
checkw docs/adr_0080.md "**D3.6 The lend across cores"
checkw docs/adr_0080.md "\`ulimit -s 65536\`"
checkw docs/adr_0080.md "6. **The host's deadline rule [rev 2: C1; an addition, A-Q1 (xxxi)].**"
checkw docs/adr_0080.md "**a host \`FATAL cores-stall\` under this rule is a finding, never a timing artefact**"
checkw docs/adr_0080.md "Delta_h = 1 s and Delta_lock_h = 100 ms of worker CPU time"
checkw docs/adr_0080.md "| 8 [rev 2: C2 (a)] | **\`am_bus_present_window\`**"
checkw docs/adr_0080.md "| 9 [rev 2: C2 (b)] | **machine teardown**"
checkw docs/adr_0080.md "1,170 lines closed by one step, measured"
checkw docs/adr_0080.md "**A-Q2 - Does he confirm O1 with the corrected wait target?"
checkw docs/adr_0080.md "**The cost is unchanged** in order and bound"
checkw docs/adr_0080.md "R-K-WORST-REPLAY"
checkw docs/adr_0080.md "T-WAKE-LAT"
checkw docs/adr_0080.md "The order of calls inside a step is therefore compared exactly for steps of at most 511 lines"
checkw specs/denise_core1_host.md "## Revision log"
checkw specs/denise_core1_host.md "### 3.11 T-TEARDOWN"
checkw specs/denise_core1_host.md "### 3.12 T-WAKE-LAT"
checkw specs/denise_core1_host.md "**CS10 [rev 2: C6 (iv)]**"
checkw specs/denise_core1_host.md "the exporter's own accumulation"
checkw specs/denise_core1_host.md "run S"
checkw specs/denise_core1_host.md "negative control"
# claims withdrawn by revision 2 (absent from the ADR and the spec)
checkn docs/adr_0080.md "waits (\`WAIT_WRAP\`, the deadline name \`wrap\`) for \`replayed_serial >= wrap_serial\`"
checkn docs/adr_0080.md "call order exact for steps up to 400 lines"
checkn specs/denise_core1_host.md "(\`rom_nasty_blit\` with a larger BLTSIZE, a test size and not a bound)"
checkn specs/denise_core1_host.md "a clock hook on \`CLOCK_MONOTONIC\`, \`delta\` = 100 ms"

echo
if [ $FAIL = 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
