#!/usr/bin/env bash
# R0542 Gate 0 - every passage docs/gate0_research.md quotes lives where it is said to live (R0460's rule: "A quotation that does not
# grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one space; GATE0_RESEARCH_PROTOCOL
# A-iv-ter), with the excerpts' '#' header lines stripped first. Kinds of check:
#   chk*    a short excerpt of an Arm document, committed by an earlier release and read from ITS directory (never copied here);
#   checkr  a line of the repository, read from the BASE COMMIT (341e985e, R0541's freeze: the tree this Gate researched), not the working
#           tree, which later Gates change by design; a missing commit fails closed;
#   checkn  an ordering of two lines of one file at the base (line of A < line of B);  checkc  a count of a pattern in one file at the base;
#   checka  the ABSENCE of a pattern in a file at the base;
#   checkf  the recorded output of one of this release's own derivations (p_*.out, arithmetic, golden_framelines);  checkfa its absence;
#   checkg  a git fact.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
R33="$ROOT/releases/R0533_SMP_Substrate_Gate0/docs/sources"
R36="$ROOT/releases/R0536_Barrier_Instrument/docs/sources"
R40="$ROOT/releases/R0540_Cores_Allocation/docs/sources"
R60="$ROOT/releases/R0460_Image_Layout_Policy/docs/sources"
BASE=341e985e
FAIL=0; N=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
chk() { N=$((N+1)); if flat "$1/$2" | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $2: \"$3\""; else echo "  [FAIL] $2 does NOT contain: \"$3\""; FAIL=1; fi; }
check33() { chk "$R33" "$1" "$2"; }
check36() { chk "$R36" "$1" "$2"; }
check40() { chk "$R40" "$1" "$2"; }
check60() { chk "$R60" "$1" "$2"; }
checkf() { N=$((N+1)); if tr '\n\t' '  ' < "$HERE/$1" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checkfa() { N=$((N+1)); if tr '\n\t' '  ' < "$HERE/$1" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [FAIL] $1 contains (it must not): \"$2\""; FAIL=1; else echo "  [PASS] $1 does not contain: \"$2\""; fi; }
checkr() { N=$((N+1)); local pat; pat=$(printf '%s' "$2" | tr -s ' '); if git -C "$ROOT" show "$BASE:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$pat"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
checka() { N=$((N+1)); local pat; pat=$(printf '%s' "$2" | tr -s ' '); if git -C "$ROOT" show "$BASE:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$pat"; then echo "  [FAIL] $1 contains (it must not): \"$2\""; FAIL=1; else echo "  [PASS] $1 does not contain: \"$2\""; fi; }
checkn() { N=$((N+1)); local a b; a=$(git -C "$ROOT" show "$BASE:$1" 2>/dev/null | LC_ALL=C /bin/grep -a -n -F -m1 -- "$2" | cut -d: -f1); b=$(git -C "$ROOT" show "$BASE:$1" 2>/dev/null | LC_ALL=C /bin/grep -a -n -F -m1 -- "$3" | cut -d: -f1); if [ -n "$a" ] && [ -n "$b" ] && [ "$a" -lt "$b" ]; then echo "  [PASS] $1: line $a ($2) precedes line $b ($3)"; else echo "  [FAIL] $1: '$2' ($a) does not precede '$3' ($b)"; FAIL=1; fi; }
checkc() { N=$((N+1)); local c; c=$(git -C "$ROOT" show "$BASE:$1" 2>/dev/null | LC_ALL=C /bin/grep -a -c -F -- "$2"); if [ "$c" = "$3" ]; then echo "  [PASS] $1: $c x \"$2\""; else echo "  [FAIL] $1: $c x \"$2\", want $3"; FAIL=1; fi; }
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }

echo "=== Arm documents (excerpts of R0460, R0533, R0536, R0540; cited by path) ==="
check36 ddi0487_md_b2_12_exclusives_monitor.txt "Any successful write to the marked block by any other observer in the shareability domain of the memory location is guaranteed to clear the marking."
check36 ddi0487_md_d1_7_wfe_wakeup_sev_latency.txt "An event caused by the clearing of the global monitor for the PE."
check40 ddi0487_md_d14_3_cpu_cycles_wfe.txt "The counter increments on every cycle when the PE is not in WFI or WFE state."
check33 a72_trm_r0p3_per_core_pmu_map.txt "0x130000 - 0x13FFFF Core 1 PMU"
check33 a72_trm_r0p3_hcr_el2_imo_twe.txt "WFE instruction is not trapped."
check60 a72_trm_r0p3_mdcr_el2_hpmn.txt "Defines the number of Performance Monitors counters that are accessible from Non-secure EL1"
check60 a72_trm_r0p3_mdcr_el2_tpm.txt "any valid Non-secure EL0 or EL1 access to the Performance Monitors registers is trapped to Hyp mode."
check60 a72_trm_r0p3_pmu_register_widths.txt "RW 32-bit Performance Monitors Event Count Registers"
check60 a72_trm_r0p3_pmu_counters_and_access.txt "The processor PMU provides six counters."
check60 a72_trm_r0p3_pmu_events.txt "L1D_CACHE_WB"
check60 a72_trm_r0p3_pmu_events.txt "L2D_CACHE_REFILL"
check60 a72_trm_r0p3_pmu_events.txt "BUS_ACCESS"

echo "=== the ratified texts (read from the base commit) ==="
A79=docs/adr/0079-cores-allocation-and-schedule-contract.md
A80=docs/adr/0080-denise-replay-on-core-1-cores-schedule.md
A70=docs/adr/0070-board-hash-image.md
[ -f "$ROOT/$A70" ] || A70=$(cd "$ROOT" && ls docs/adr/0070-*.md | head -1)
checkr $A80 'the worker waits with `ldaxr x1, [pub]; cmp x1, <replayed>; b.ne run; wfe; b loop`'
checkr $A80 'brackets each replay with the PMU pair'
checkr $A80 'Board options** (R0542, named here so nothing is invented later): `AMINDS_SMP_CORES` (default OFF; defines `AM_CORES`; requires `AMINDS_SMP`) and `AMINDS_CORES_K` (defines `AM_CORES_SWITCH`; requires `AMINDS_SMP_CORES`)'
checkr $A80 '`CORES_K` without `CORES`; `CORES_K` without `AMINDS_KICKSTART_ROM`.'
checkr $A80 'while ((r = load_acquire(replayed_serial)) < (p = load_acquire(pub)))'
checkr $A80 '**It never waits**; the idle wait is the HAL'"'"'s (D12).'
checkr $A80 '`pub` is not stored in an S field'
checkr $A80 'a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles'
checkr $A80 '`[BF] <n> <frame_hash 16 hex> <lines>`'
checkr $A80 "an amendment of ADR-0070's grammar"
checkr $A80 "the board's main loop must test the flag after every \`am_machine_step\` return"
checkr $A80 'a worst replay above Delta / 100 (1 ms) is a finding'
checkr $A80 '`am_machine_present_window` BEFORE `am_machine_cores_start`'
checkr $A80 'W9 gains a sixth rule (no `__aarch64_*` symbol in the image'
checkr $A80 'A per-replay hook inside `am_cores_worker_run`'
checkr $A80 'a link-time `-Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only`'
checkr $A79 'its design is ADR-0080'"'"'s'
checkr $A80 '`board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each'
checkr $A80 'a pair that never waited is INVALID, not a pass'
checkr $A80 '**at least 80 counted fields of each class**'
checkr $A80 '`FATAL cores-stall wait='
checkr $A80 'is **R0542'"'"'s**; it adds one cell and one reader set at that release'
checkr $A80 'R0542 reruns R0541'"'"'s host tests with the real assembly worker'
checkr $A79 'In tripwire (K) images only, the worker programs and reads **its own core'"'"'s** PMU'
checkr $A79 'no `blr` and no `br` at all in the C range'
checkr $A79 'the busy `x_d` (p50, p99, max) against R0536'"'"'s sleeping 12-15 / 50-60 / 101-156 ticks'
checkr $A79 "core 0's row-consumption cycles a line"
checkr $A79 'In tripwire images core 0 executes no `WFE` and no `WFI` anywhere inside a counted field'
checkr $A79 'the refusal is restored if it does not'
checkr $A79 'R-UART-RX-DAMAGE'
checkr $A79 'is charged to the P class'"'"'s counted fields, or reported separately; never to S'
checkr $A70 'A damaged capture is reported as damaged, never as a divergence.'
checkr $A70 '`<check>` is FNV-1a over this line'"'"'s own preceding text, so a garbled `[BH]` line is detected too'
checkr docs/adr/0057-image-layout-policy.md 'D6.0-class output decided for measurement reasons'
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md 'Gates 2-3 on Opus unless its own Gate 0 says otherwise'
checkr releases/R0540_Cores_Allocation/docs/gate0_research.md '`x_d` busy: the worker stamps `CNTPCT_EL0` on entry'
checkr releases/R0535_Secondary_Release/docs/gate4_board_sitting.md '| `mdcr_el2` | `0x00000006` |'
checkr releases/R0535_Secondary_Release/docs/gate4_board_sitting.md 'HPMN = 6'
checkr releases/R0541_Denise_Core1/docs/gate0_research.md 'six refusals at configure'

echo "=== the code at the base commit ==="
checkr src/hal/rpi4/smp_entry.S 'and     x21, x21, #0xff                  /* n = Aff0 */'
checkr src/hal/rpi4/smp_entry.S 'b       smp_bar_worker                   /* ADR-0075 D8'
checkr src/hal/rpi4/smp_entry.S 'mov     x0, #0x80000000'
checkr src/hal/rpi4/smp_layout.h '#define SMP_STACK_SIZE      16384'
checkr src/hal/rpi4/CMakeLists.txt 'AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is the proof that the board computes what the host computes and no board hash capture with the substrate exists (ADR-0078 D2)'
checkr src/hal/rpi4/CMakeLists.txt 'set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto")'
checkr src/hal/rpi4/CMakeLists.txt 'set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")'
checkr src/hal/rpi4/CMakeLists.txt 'set_source_files_properties(substrate_probe.c PROPERTIES COMPILE_OPTIONS "-fno-lto")'
checkr src/hal/rpi4/CMakeLists.txt 'add_link_options(-O3 -mcpu=cortex-a72 -flto)'
checkr src/hal/rpi4/main.c 'static am_machine_t g_machine;'
checkr src/hal/rpi4/main.c '_Static_assert(sizeof(am_machine_t) == 1486032u'
checkn src/hal/rpi4/main.c 'smp_rpi4_release_all();' 'status_init = am_machine_init(&g_machine);'
checkr src/hal/rpi4/main.c 'guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE'
checkr src/hal/rpi4/mmu.h 'am_machine_t is 1,486,032 bytes since R0532'
checkr src/hal/rpi4/link.ld '16 KiB stack, core 0 only - no other core reaches C code'
checkr src/hal/rpi4/guest.c 'am_machine_present_window(m, g_ks_win_line0, g_ks_win_lines, g_ks_win_per0, g_ks_win_pers) != AM_OK'
checkr src/hal/rpi4/guest.c 'am_status_t st = am_machine_step(m);'
checkr src/hal/rpi4/guest.c 'ks_put_hex(m->denise.colour[0], 4);'
checkc src/hal/rpi4/guest.c 'am_machine_shutdown(' 14
checkn src/hal/rpi4/guest.c 'am_machine_present_start(m, g_ks_plog)' 'am_status_t st = am_machine_step(m);'
checkr src/hal/rpi4/board_hash.h 'a direct print (the status line, the LED, the rewind'
checkr src/hal/rpi4/am_pmu_rpi4.h 'which is compiled into * EVERY image'
checkr src/hal/rpi4/am_pmu_rpi4.h 'A 0 VOIDS the reading'
checkr src/hal/rpi4/smp_bar.c '#define BAR_TAINT       32u'
checkr src/hal/rpi4/smp_bar_worker.S 'ldaxr   x1, [x9]'
checkr src/hal/rpi4/smp_rpi4.c 'for (;;) { __asm__ volatile("wfe"); }'
checkr src/machine/am_cores.c 'unsigned am_cores_worker_run(am_cores_t *c)'
checkr src/machine/am_cores.c 'return n;'
checkr src/machine/am_cores.c 'den->lock_me = 2u;'
checkr include/aminds/am_cores.h 'unsigned am_cores_worker_run(am_cores_t *c);'
checkr include/aminds/am_bus.h 'am_cores_stall_t stall;'
checkr include/aminds/am_machine.h 'am_status_t am_machine_cores_set_class(am_machine_t *machine, int p);'
checkr src/machine/am_bus.c 'if (log->win_pers != 0u) {'
checkr src/machine/am_bus.c 'outside the declared lines: header-only, no colour'
checkr tools/refexport/refexport.c 'rh = rx_fnv1a64(rh, col, (size_t)units * sizeof(uint16_t));'
checkr tools/refexport/refexport.c 'if (l->flags & 1u) vpos = 0u;'
checkr tools/refexport/refexport.c 'static void on_frame(void *ctx) { ((rx_state_t *)ctx)->field_done = 1; }'
checkr tools/refexport/refexport.c '"F %u %016llx %016llx %u %u %d\n"'
checka tools/refexport/refexport.c 'present_window'
checkr tests/check_component_observation.sh 'R16 (a): the sink invocations (->on_line(, ->on_frame(, ->on_sample() are at'
checkr tests/check_component_observation.sh 'R18 (a): the instruments'"'"' list (every m-> path, its sites and class) differs at'
checkr tests/check_pmu_confinement.sh 'ALLOWED="src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S'
checkr tools/board_compare.sh 'is DAMAGE (never a divergence)'

echo "=== this release's recorded derivations ==="
checkf p_offsets.out 'sizeof 5060736'
checkf p_offsets.out 'cores 3217920 pub 3217920'
checkf p_offsets.out 'denise 1324928 repl 1333120'
checkf p_size.out '2682560'
checkf p_size.out '6257344'
checkf p_size.out 'kernel8.img bytes: 631348'
checkf p_size.out 'kernel8.img bytes: 635444'
checkf p_size.out 'b-nolto: 0'
checkf p_size.out '000000000020bb00 B g_machine'
checkf p_stack.out 'am_cores_worker_run 80 static'
checkf p_stack.out 'am_denise_replay 96 static'
checkf p_stack.out 'den_replay_range 176 static'
checkf p_wrap.out '<smp_den_worker_main>: calls <am_denise_replay>'
checkf p_wrap.out '<bus_den_hand_over.lto_priv.0>: calls <am_denise_replay>'
checkf p_wrap.out '<am_machine_step.constprop.0>: calls <__wrap_am_denise_replay>'
checkf p_wrap.out '<am_cores_worker_run>: calls <__wrap_am_denise_replay>'
checkf p_w9_lto.out "('am_denise_reset'"
checkf p_w9_lto.out "('den_apply_entry'"
checkf p_w9_lto.out "('smp_den_worker_main'"
checkfa p_w9_lto.out "'br'"
checkfa p_w9_lto.out "'blr'"
checkfa p_w9_lto.out "'msr'"
checkfa p_w9_lto.out "'mrs'"
checkfa p_w9_lto.out "'wfe'"
checkf p_w9_nolto.out "('am_lock_take'"
checkfa p_w9_nolto.out "('am_denise_reset'"
checkfa p_w9_nolto.out "'br'"
checkf p_wfe.out '<smp_core0_fatal>: wfe'
checkf p_wfe.out '<park_loop>: wfe'
checkf p_pne.out 'b.ne: in 200 ms with pub < replayed: worker left wfe 0 times'
checkf p_pne.out 'called the C function 0 times'
checkf arithmetic.out '1 tick = 27.910 cycles'
checkf arithmetic.out 'Delta = 5400000 ticks = 100.0 ms = 150714000 cycles'
checkf arithmetic.out 'Delta/100 = 54000 ticks = 1.00 ms'
checkf arithmetic.out '229 queued records'
checkf arithmetic.out '7.31 ms / 8.56 ms'
checkf arithmetic.out 'in 54 MHz ticks 4696.24'
checkf arithmetic.out 'counted fields per window: 218, per class 109; one extra print: 93 per class; two: 77'
checkf arithmetic.out '0.58 % of a 48,128-cycle replay'
checkf golden_framelines.out 'state_of_the_art: F lines 12800, frame_lines not 312/313: 3916'
checkf golden_framelines.out 'capricorn_one: F lines 12000, frame_lines not 312/313: 0'
checkf golden_framelines.out 'workbench_13: F lines 6000, frame_lines not 312/313: 0'

echo "=== git facts ==="
checkg "the base commit is an ancestor of HEAD" merge-base --is-ancestor "$BASE" HEAD
checkg "no tracked file of src, include, tools, tests, reference, docs/adr or the root CMakeLists.txt differs from HEAD" diff --quiet HEAD -- src include tools tests reference docs/adr CMakeLists.txt
# 2026-10-12 (ADR-0081 ratification): this Gate 0 fact is about the Gate 0 commit (5597a019), not a moving HEAD;
# the ratification edits docs/adr and Gate 3 edits src by design.
checkg "the base's src, include, tools, tests, reference, docs/adr equal the Gate 0 commit's (no commit by this Gate)" diff --quiet "$BASE" 5597a019 -- src include tools tests reference docs/adr CMakeLists.txt

echo
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($N checks)"; else echo "SOME QUOTATIONS MISSING ($N checks)"; exit 1; fi
