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
checkw docs/adr_0080.md "twenty-two mutants"
checkw specs/denise_core1_host.md "e010e31a398619ac"
checkw specs/denise_core1_host.md "**Gates 2 and 3 on Opus, Gates 0, 1, 4, 5 on Sonnet**"
checkw specs/denise_core1_host.md "The first Gate 3 commit deletes E-LPROF and nothing else"
# every A-Q1 addition is present: (i) .. (xxix)
for r in i ii iii iv v vi vii viii ix x xi xii xiii xiv xv xvi xvii xviii xix xx xxi xxii xxiii xxiv xxv xxvi xxvii xxviii xxix; do checkw docs/adr_0080.md "- **($r)**"; done
# every mutant row 1..22 is present in D13
for k in $(seq 1 22); do checkw docs/adr_0080.md "| $k | "; done
# claims withdrawn
checkn docs/adr_0080.md "P holds \`pub\`, \`mode\` and \`epoch\`"

echo
if [ $FAIL = 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
