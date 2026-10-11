#!/usr/bin/env bash
# R0541 Gate 0 - every passage docs/gate0_research.md quotes lives where it is said to live (R0460's rule: "A quotation that does not
# grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one space; GATE0_RESEARCH_PROTOCOL
# A-iv-ter), with the excerpts' '#' header lines stripped first. Four kinds of check:
#   check*  a short excerpt of an Arm document, committed by an earlier release and read from ITS directory (never copied here);
#   checkr  a line of the repository, read from the BASE COMMIT (59c8fe54, R0540's freeze: the tree this Gate researched), not the
#           working tree, which later Gates change by design; a missing commit fails closed;
#   checkf  the recorded output of one of this release's own derivations (layout_offsets, atomics_codegen, sweeps, arithmetic);
#   checkg  a git fact.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
R33="$ROOT/releases/R0533_SMP_Substrate_Gate0/docs/sources"
R36="$ROOT/releases/R0536_Barrier_Instrument/docs/sources"
R40="$ROOT/releases/R0540_Cores_Allocation/docs/sources"
BASE=59c8fe54
FAIL=0; N=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
chk() { N=$((N+1)); if flat "$1/$2" | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $2: \"$3\""; else echo "  [FAIL] $2 does NOT contain: \"$3\""; FAIL=1; fi; }
check33() { chk "$R33" "$1" "$2"; }
check36() { chk "$R36" "$1" "$2"; }
check40() { chk "$R40" "$1" "$2"; }
checkf() { N=$((N+1)); if tr '\n\t' '  ' < "$HERE/$1" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkr() { N=$((N+1)); if git -C "$ROOT" show "$BASE:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }

echo "=== Arm documents (excerpts of R0533, R0536, R0540; cited by path) ==="
check36 ddi0487_md_b2_12_exclusives_monitor.txt "Any successful write to the marked block by any other observer in the shareability domain of the memory location is guaranteed to clear the marking."
check36 ddi0487_md_b2_12_5_single_outstanding_monitor_clear.txt "The Exclusives monitor can be cleared at any time without an application-related cause, provided that such clearing is not systematically repeated"
check36 ddi0487_md_d1_7_wfe_wakeup_sev_latency.txt "An event caused by the clearing of the global monitor for the PE."
check36 ddi0487_md_k11_message_passing_wfe.txt "Weakly-ordered message passing can be solved by the use of Load-Acquire and Store-Release instructions when accessing the communications flag"
check36 ddi0487_md_d12_counter_ordering.txt "Reads of CNTPCT_EL0 can occur speculatively and out of order relative to other instructions executed on the same PE."
check33 a72_trm_r0p3_l2_cache_coherency.txt "The SCU uses hybrid Modified Exclusive Shared Invalid (MESI) and Modified Owned Exclusive Shared Invalid (MOESI) protocols to maintain coherency between the individual L1 data caches and the L2"
check33 a72_trm_r0p3_per_core_pmu_map.txt "0x130000 - 0x13FFFF Core 1 PMU"
check33 a72_trm_r0p3_wfe_sev.txt "The WFE instruction ensures that all explicit memory accesses occurred before the WFE instruction in program order, have completed."
check40 ddi0487_md_d14_3_cpu_cycles_wfe.txt "The counter increments on every cycle when the PE is not in WFI or WFE state."
check40 ddi0487_md_d14_3_cpu_cycles_wfe.txt "Otherwise, it is IMPLEMENTATION SPECIFIC whether the counter counts."

echo "=== the ratified texts (read from the base commit) ==="
ADR79=docs/adr/0079-cores-allocation-and-schedule-contract.md
checkr $ADR79 "A cores schedule is any schedule in which a process of Manifest 17.3 runs on a core other than the bus process's."
checkr $ADR79 "Every cell shared between cores has one writer, one named reader set and a stated ordering"
checkr $ADR79 "Denise's private image shares no 64-byte cache line with any word the bus writes"
checkr $ADR79 "Replacing the three-writer form by a single-writer form is open to ADR-0080 and would amend ADR-0066 D4"
checkr $ADR79 "Queue ordering is expressed with C11 atomics in \`src/machine\`, not ARM barriers"
checkr $ADR79 "R0522's frozen test closes 585 lines"
checkr $ADR79 "256 leaves 27 records (12 %) above the peak"
checkr $ADR79 "whether the reset drain (D2.6 (e)) empties the pool first, so that this open never refuses"
checkr $ADR79 "A full ring on cores is a terminal latch, not a block"
checkr $ADR79 "One extra pair of boots with a delay drawn from a fixed LFSR before each replay is proposed"
checkr $ADR79 "R0541 deletes it whole."
checkr $ADR79 "the refusal is restored if it does not"
checkr $ADR79 "fewer counted fields than a minimum declared by R0541's Gate 1 before any capture"
checkr $ADR79 "within a tolerance ADR-0080 derives (the generic counter's tick granularity over a counted window)"
checkr $ADR79 "SSPSSPSSPSSPPPPP"
checkr $ADR79 "R-CORES-DEFAULT"
checkr $ADR79 "The deadline's timer and its print go through the HAL"
checkr $ADR79 "an instruction scan of the linked ELF over the address range reachable from the worker's one C function by direct branches"
checkr $ADR79 "no \`blr\` and no \`br\` at all in the C range"
checkr $ADR79 "The stop is real"
checkr docs/adr/0066-denise-process.md "on cores it goes out at the first hook or barrier after Denise produced it"
checkr docs/adr/0066-denise-process.md "on cores \`on_frame\` is the bus's wrap and the field's rows reach the sink at the following hooks and barriers, stamped"
checkr docs/adr/0066-denise-process.md "No hardware bound exists: with \`BLTPRI\` set a blit denies the 68000 every slot for its span"
checkr Aminds_Development_Manifest_v2.1.md "at its end is the machine's only synchronisation point"
checkr Aminds_Development_Manifest_v2.1.md "No cross-core wait inside a line."
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "on the deferred schedule \`on_frame\` fires only from the row delivery while the beam is at (0,0)"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "R-SK7-CORES"
checkr releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md "the bar is stricter than the Reference's own heavy-phase speed"
checkr releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md "**95.75** | **76.50**"
checkr releases/R0537_Line_Profile/docs/gate4_board_sitting.md "| \`md\` (Denise) p50 / p99 | 56,320 / 64,512 | 56,320 / 64,512 | 48,128 / 56,320 | 48,128 / 101,376 |"

echo "=== the code at the base: the placement of the wait, the gates, the marker ==="
checkr src/machine/am_bus.c "bus_den_close(bus); bus_den_open(bus, 0u); } AM_ENGINE_PROF_BEGIN(CHIP, 0u) status = am_chipset_tick(bus->chipset, bus->timing, storage);"
checkr src/machine/am_bus.c "if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }"
checkr src/machine/am_bus.c "bus_den_open(bus, 1u); /* (frame, vpos) after am_timing_reset; first executed clock 1 */"
checkr src/machine/am_bus.c "bus->den_open = n_recs - 1u;"
checkr src/machine/am_bus.c "if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {"
checkr src/machine/am_bus.c "if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;"
checkr src/machine/am_bus.c "if (bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) { slot->flags = (uint8_t)(slot->flags | AM_PRES_F_END_OF_FIELD);"
checkr src/machine/am_bus.c "The marker flag is HEAD's on_frame guard"
checkr src/machine/am_bus.c "if (deliver && bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) {"
checkr src/machine/am_bus.c "if ((slot->flags & AM_PRES_F_END_OF_FIELD) != 0u && bus->display != NULL && bus->display->on_frame != NULL) {"
checkr src/machine/am_bus.c "bus->fields_closed++;"
checkr src/machine/am_bus.c "if (bus->pres != NULL) { if (deliver) bus_pres_push_row(bus, &line); am_denise_ring_release(bus->denise); continue; }"
checkr src/machine/am_bus.c "if (bus == NULL || log == NULL || !bus->initialized || bus->pres != NULL || bus->den_defer) {"
checkr src/machine/am_bus.c "am_bus_present(bus); bus->display = sink; return AM_OK; }"
checkr src/machine/am_machine.c "if (!machine->bus.den_defer && !machine_paula_idle(machine)) {"
checkr src/machine/am_machine.c "pre = am_denise_take_merge(&machine->denise, upto, keys);"
checkr src/machine/am_machine.c "machine_merge(machine, s_first, k);"
checkr src/machine/am_machine.c "am_bus_t.den_defer - schedule-dependent (the schedule switch itself)"
checkr include/aminds/am_machine.h "am_denise_t denise; am_den_record_t den_rec[2]; am_den_closed_t den_closed[4096];"
checkr include/aminds/am_denise.h "#define AM_DEN_RING 2u"
checkr include/aminds/am_denise.h "_Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u"
checkr include/aminds/am_denise.h "unsigned ring_r; /* rows released, free-running: the bus's read index (its single owner,"
checkr include/aminds/am_bus.h "uint8_t den_defer;"
checkr src/machine/am_denise.c "if (den->ring_w - den->ring_r >= AM_DEN_RING) {"
checkr src/machine/am_denise.c "uint16_t am_denise_take_merge(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])"
checkr src/machine/am_denise.c "if (rec->reset_only) { am_denise_process_reset_only(den, rec); return AM_OK; }"
checkr src/machine/am_denise.c "static const uint16_t g_clx_hits_lut[64] = {"
checkr src/hal/rpi4/guest.c "ks_put_hex(m->denise.colour[0], 4);"
checkr src/hal/rpi4/guest.c "am_status_t st = am_machine_step(m);"
checkr src/hal/rpi4/guest.c "#define KS_STATUS_CCK ((uint64_t)5u * (uint64_t)AM_TIMING_CCK_HZ_PAL)"
checkr src/hal/rpi4/smp_entry.S "b smp_bar_worker /* ADR-0075 D8: the idle loop continues in smp_bar_worker.S (assembly, no call) */"
checkr src/hal/rpi4/smp_bar_worker.S "ldaxr x1, [x9] cmp x1, x27 b.ne bw_got wfe"
checkr src/hal/rpi4/smp_rpi4.c "#if defined(AMINDS_SMP_FAULT_TEST) || defined(AMINDS_SMP_BARRIER) || defined(AMINDS_LINE_PROFILE)"
checkr src/hal/rpi4/smp_bar.c "#define BAR_TAINT 32u"
checkr src/hal/rpi4/smp_layout.h "#define SMP_FREQ_DEFAULT 54000000"
checkr src/hal/rpi4/smp_layout.h "#define SMP_STACK_SIZE 16384"
checkr src/hal/rpi4/mmu.c "| DESC_AP_RW_EL1 | DESC_SH_INNER | DESC_AF | DESC_NS;"
checkr src/hal/rpi4/CMakeLists.txt "-nostdlib"
checkr src/hal/rpi4/CMakeLists.txt "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is the proof that the board computes what the host computes"
checkr src/hal/rpi4/board_hash.c "g_part.fold = am_inrec_bh_fold(g_part.fold, hash);"
checkr tools/board_compare.sh "exactly the first n fields are compared by index (frame, first serial,"
checkr tools/refexport/refexport.c "static void on_frame(void *ctx) { ((rx_state_t *)ctx)->field_done = 1; }"
checkr tools/refexport/refexport.c "hash fnv1a64 over (vpos,units,colour[units]) per line in field order"
checkr tests/check_pmu_confinement.sh "ALLOWED=\"src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S"
checkr tests/check_smp_barrier.sh "no __aarch64_* outline atomic"

echo "=== this release's own derivations (recorded outputs) ==="
checkf layout_offsets.out "sizeof am_den_record_t 6680 (mod 64 = 24), am_den_row_t 3680, am_denise_t 15744"
checkf layout_offsets.out "am_machine_t denise off 1324496 size 15744 line64 20695..20941"
checkf layout_offsets.out "denise starts at 1324496 (mod 64 = 16, mod 128 = 80)"
checkf layout_offsets.out "am_denise_t ring_r off 15700 size 4 line64 245..245"
checkf layout_offsets.out "am_denise_t ring_w off 15696 size 4 line64 245..245"
checkf layout_offsets.out "256 records = 1710080 B; 257 rows = 945760 B; 512 rows = 1884160 B"
checkf layout_offsets.out "AM_DEN_RING=2 AM_PRES_ROWS=512 AM_PRES_SAMPLES=4096"
checkf atomics_codegen.out "<load_acq>: ldar x0, [x0]"
checkf atomics_codegen.out "<store_rel>: stlr x0, [x1]"
checkf atomics_codegen.out "<xchg>: bl 0 <__aarch64_swp4_acq>"
checkf atomics_codegen.out "<fetch_add>: ldaxr x0, [x1]"
checkf atomics_codegen.out "undefined reference to \`__aarch64_swp4_acq'"
checkf atomics_codegen.out "libgcc.a:lse-init.o:0000000000000000 B __aarch64_have_lse_atomics"
checkf sweeps.out "src/hal/rpi4/smp_lprof.c"
checkf sweeps.out "tools/check_rpi4_driver_syntax.sh"
checkf sweeps.out "src/hal/rpi4/guest.c:1152:"
checkf sweeps.out "releases/R0526_Denise_Record/tests/host/test_denise_unit.c:20"
checkf arithmetic.out "pending at a step's start (<= 1, ADR-0066 D4) + a 229-line step: 230 (slack to 255: 25)"
checkf arithmetic.out "a 585-line step with Denise replaying nothing during it: at least 330 line-start waits"
checkf arithmetic.out "a 1155-line step with Denise replaying nothing during it: at least 900 line-start waits"
checkf arithmetic.out "Delta = 100 ms = 5400000 ticks = 150714000 cycles"
checkf arithmetic.out "Delta / p99 replay = 1487 x"
checkf arithmetic.out "window: 250 fields, one status print voids 32: 218 counted, 109 of each class (8/16)"
checkf arithmetic.out "proposed minimum counted fields: 80 of each class: tolerates one extra print (93) and not two (77)"
checkf arithmetic.out "a +-1 tick read at each of 160 field ends is <= 1.85e-06 of the window"
checkf arithmetic.out "wrap wait (O1): one replay at p50 48128-56320 cycles once a field = 154-181 cycles a line"
check40 stack_usage_denise.out "den_replay_range 176 static"

echo "=== annotations of R0541 revision 2 (Gate 2 attempt 1, B1/C8): what the exporter does, at the Gate 0 base ==="
checkr tools/refexport/refexport.c "if (s->field_done) {"
checkr tools/refexport/refexport.c "snprintf(line, sizeof line, \"F %u %016llx %016llx %u %u %d\\n\", (unsigned)s->field, (unsigned long long)s->frame_hash, (unsigned long long)s->audio_hash, (unsigned)s->audio_samples, (unsigned)s->frame_lines, same);"
checkr docs/adr/0066-denise-process.md "close when a row of a later field arrives in serial order"

echo "=== git facts ==="
checkg "the base commit exists" cat-file -e "$BASE^{commit}"
checkg "the machine tree is the Reference's (R0540's identity, D7.1)" diff --quiet 8aa205e5 40be259d -- src/machine include/aminds

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; exit 0; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
