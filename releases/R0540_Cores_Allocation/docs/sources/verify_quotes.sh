#!/usr/bin/env bash
# R0540 Gate 0 - every passage docs/gate0_research.md quotes from an Arm document lives in a committed excerpt that
# CONTAINS it, and every quoted line of the repository is present (R0460's rule: "A quotation that does not grep is
# not a citation."). Matching is done on FLATTENED text (newlines and runs of blanks -> one space; GATE0_RESEARCH_PROTOCOL
# A-iv-ter), with the excerpts' '#' header lines stripped first. Excerpts of R0533/R0536/R0539 are read from their own
# directories, never copied here. Repository lines are read from the base commit (a24bc5d1: the Components on Cores
# milestone's opening), not the working tree, which later Gates change by design. A missing commit fails closed.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R33="$HERE/../../../R0533_SMP_Substrate_Gate0/docs/sources"
R36="$HERE/../../../R0536_Barrier_Instrument/docs/sources"
R39="$HERE/../../../R0539_SMP_Flip/docs/sources"
ROOT="$(cd "$HERE/../../../.." && pwd)"
FAIL=0; N=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
chk() { N=$((N+1)); if flat "$1/$2" | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $2: \"$3\""; else echo "  [FAIL] $2 does NOT contain: \"$3\""; FAIL=1; fi; }
check()   { chk "$HERE" "$1" "$2"; }
check33() { chk "$R33" "$1" "$2"; }
check36() { chk "$R36" "$1" "$2"; }
check39() { chk "$R39" "$1" "$2"; }
BASE_COMMIT=a24bc5d1
checkr() { N=$((N+1)); if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
# the derived output of this release's own script, read from the working tree
checkf() { N=$((N+1)); if tr '\n\t' '  ' < "$HERE/$1" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }
# git facts: a command that must succeed (or, with 'not', must fail)
checkg() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [PASS] git $*: $d"; else echo "  [FAIL] git $*: $d"; FAIL=1; fi; }
checkgn() { N=$((N+1)); local d="$1"; shift; if git -C "$ROOT" "$@" >/dev/null 2>&1; then echo "  [FAIL] git $*: $d (it succeeded)"; FAIL=1; else echo "  [PASS] git $*: $d (absent, as claimed)"; fi; }

echo "=== DDI 0487 M.d (this release's two excerpts) ==="
F=ddi0487_md_d24_5_4_pmceid0_el0.txt
check $F "Defines which Common architectural events and Common microarchitectural events are implemented, or counted, using PMU events in the ranges 0x0000 to 0x001F and 0x4000 to 0x401F."
check $F "ID[n] corresponds to Common event n."
check $F "The Common event is implemented."
F=ddi0487_md_d14_1_pmu_event_numbers.txt
check $F "0x0014 0x0015 0x0016 0x0017 0x0018 0x0019 0x001A"
check $F "L1I_CACHE L1D_CACHE_WB L2D_CACHE L2D_CACHE_REFILL L2D_CACHE_WB BUS_ACCESS MEMORY_ERROR"
check $F "Level 1 instruction cache access. Level 1 data cache write-back. Level 2 data cache access. Level 2 data cache refill. Level 2 data cache write-back. Bus access."

echo "=== Cortex-A72 TRM r0p3 excerpts of R0533 and R0536 (cited by path) ==="
F=a72_trm_r0p3_cpuectlr_smpen.txt
check33 $F "0 requests, disables instruction prefetch."
check33 $F "3 requests. This is the reset value."
check33 $F "22 requests. This is the reset value."
check33 $F "ay Write access if ACTLR_EL3.CPUECTLR is 1."
check33 $F "In the Cortex-A72 processor, the L1 data cache and L2 cache are always coherent, for shared or non- shared data, regardless of the value of the SMPEN bit."
F=a72_trm_r0p3_actlr_el2.txt
check33 $F "L2ACTLR access control"
check33 $F "L2ECTLR access control"
check33 $F "The register is not accessible from Non-secure EL1."
check36 a72_trm_r0p3_l2ectlr_access.txt "am Write access if ACTLR_EL3.L2ECTLR is 1 and ACTLR_EL2.L2ECTLR is 1"
check39 ddi0487_md_d1_4_6_4_async_masking_text.txt "An interrupt can be masked. A masked interrupt is not taken and remains pending."

echo "=== the derived stack figure (this release's script output) ==="
checkf stack_usage_denise.out "den_replay_range 176 static"
checkf stack_usage_denise.out "am_denise_replay 96 static"
checkf stack_usage_denise.out "den_apply_entry 16 static"
checkf stack_usage_denise.out "am_denise_reset 16 static"
checkf stack_usage_denise.out "memset 0 static memcpy 0 static"
checkf stack_usage_denise.out "sizeof am_den_record_t 6680 sizeof am_den_row_t 3680 sizeof am_denise_t 15744"
checkf class_table_search.out "period 16, modulo 4: 224 solutions, e.g. SSSSSPSPPSPSPPPP"
checkf class_table_search.out "period 16, modulo 8: 0 solutions"
checkf class_table_search.out "period 40: 0 solutions"

echo "=== this repository's own lines the record relies on (at $BASE_COMMIT) ==="
checkr Aminds_Development_Manifest_v2.1.md "Every in-line dependency is inside the bus process, on one core, or is the schedule's one pipelined dependency"
checkr Aminds_Development_Manifest_v2.1.md "Inside a line the schedule has exactly one dependency: the bus process before Denise, pipelined;"
checkr Aminds_Strategic_Roadmap_v2.1.md "Allocation is an implementation decision per release (Manifest §13.5), decided from the Reference's profiles and the barrier cost."
checkr Aminds_Strategic_Roadmap_v2.1.md "the speedup is measured **in board units** against the Frozen Reference baseline"
checkr docs/adr/0077-smp-substrate-go-no-go.md "the phase must show a line **\`T <= 96,450\` cycles**"
checkr docs/adr/0077-smp-substrate-go-no-go.md "**if the bar is not met, the milestone returns to Francesco.**"
checkr docs/adr/0077-smp-substrate-go-no-go.md "E-LPROF passes to *Components on Cores*' Gate 0."
checkr docs/adr/0077-smp-substrate-go-no-go.md "is still 1.549 against the bar 1.306"
checkr docs/adr/0077-smp-substrate-go-no-go.md "statistic of \`T\` over the phase is \"a line \`T\`\" on a running parallel machine"
checkr docs/adr/0078-substrate-in-shipped-images.md "a paced window hides a cost in the governor's wait"
checkr docs/adr/0078-substrate-in-shipped-images.md "with a hash-image sitting of Francesco's that \`board_compare.sh\` passes"
checkr docs/adr/0074-secondary-core-release.md "Q1 (2026-10-10): C on a secondary waits for *Components on Cores*."
checkr docs/adr/0074-secondary-core-release.md "so *Components on Cores* starts from a size proven for a machine-running core (R-SMP-STACKSIZE: chosen, not derived)"
checkr docs/adr/0074-secondary-core-release.md "**Secondaries never print, never call \`uart0_*\` or \`am_pmu_rpi4_*\`"
checkr docs/adr/0075-cross-core-barrier-instrument.md "### D4 — Waiting: monitor wake-up in the shadow, a spin on core 0"
checkr docs/adr/0066-denise-process.md "the record queue's depth must cover a maximal step's line ends, or records without entries must be compact (R-DN4's constraint)"
checkr docs/adr/0066-denise-process.md "The replay of line N** runs after record N has **closed**"
checkr docs/adr/0072-presentation-detached.md "it is the shape *Components on Cores* must choose in place of E-PRES-FULL (Q4)"
checkr docs/adr/0072-presentation-detached.md "| **R-PRES-DEFER** (new) | a logged machine runs the host schedule only; the deferred schedule has no log |"
checkr src/machine/am_bus.c "R0528 (ADR-0072 D3, R-PRES-DEFER): a logged machine runs the host schedule only"
checkr src/machine/am_bus.c "AM_LPROF_DEN_BEGIN()"
checkr src/machine/am_bus.c "AM_LPROF_PAULA_BEGIN()"
checkr src/machine/am_bus.c "if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }"
checkr src/machine/am_bus.c "which Paula has not finished"
checkr src/hal/rpi4/smp_layout.h "#define SMP_STACK_SIZE 16384"
checkr src/hal/rpi4/smp_layout.h "#define SMP_STK_PATTERN"
checkr src/hal/rpi4/am_pmu_rpi4.h "#define AM_PMU_EV_L1D_CACHE_REFILL 0x03u"
checkr include/aminds/am_denise.h "#define AM_DEN_RING 2u"
checkr reference/README.md "**Named commit: \`8aa205e5\`**"
checkr reference/README.md "\`corrections/R0530_level_latch.patch\`"
checkr reference/README.md "\`corrections/R0531_last_sector.patch\`"
checkr NEXT_BENCH_SITTING.md "(macchina prima di R0518)"
checkr PLATFORM_INPUT_MILESTONE_STATE.md "R0499-OQ1 — THE DEMO'S HEAVY PHASE READS 95 ON \`r0496-bench\` WHERE IT READ 98 ON \`r0484-bench\`"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "an asynchronous flip needs a timer interrupt (GIC source ruling, or the legacy routing to verify in the datasheet) or the cores"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "Il GIC resta fuori e va a Components on Cores"
checkr COMPONENTS_ON_CORES_MILESTONE_STATE.md "R-GNG-REFSTALE** (new) | the Frozen Reference's board line is the stale \`ratio\` 95 (R0499-OQ1), context only"

echo "=== committed captures and records of R0510, R0536-R0539 (at $BASE_COMMIT) ==="
checkr releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md "\`ratio\` 99–102 throughout"
checkr releases/R0537_Line_Profile/docs/gate4_board_sitting.md "| **share \`ΣD'/(ΣI + ΣD')\`, OFF pooled** | **43.63 %** | **43.70 %** | **35.66 %** | **40.38 %** |"
checkr releases/R0537_Line_Profile/docs/gate4_board_sitting.md "| \`P̄\` / \`R̄\` / \`H̄\` | 423.4 / 4,125.8 / 494.9 |"
checkr releases/R0537_Line_Profile/tests/target/01-k-lp-sota-1.log "max_step_cck=45210"
checkr releases/R0537_Line_Profile/tests/target/03-k-lp-capricorn.log "max_step_cck=180"
checkr releases/R0537_Line_Profile/tests/target/04-k-lp-wb13.log "max_step_cck=182"
checkr releases/R0538_Go_No_Go/docs/gate4_computation_output.txt "cpl_OFF 127334.5 kappa 1396.4 S = cpl_OFF - kappa = 125938.1"
checkr releases/R0538_Go_No_Go/docs/gate4_computation_output.txt "T = Bbar + Xbar + C + Stall = 76431.5"
checkr releases/R0538_Go_No_Go/docs/gate4_computation_output.txt "slack 96450 - T = 20018.5 cycles = 26.19 % of T"
checkr releases/R0538_Go_No_Go/docs/gate4_computation_output.txt "beside-core break-even (approximate): s* = 42844 cycles a line, (Y4 + s*) / Y4 = x1.85 (Y4 = 50427.5)"
checkr releases/R0538_Go_No_Go/docs/gate4_computation_output.txt "context only, STALE (another image and day): the Frozen Reference's last ratio reading 95 (R0499-OQ1): T_ref = 100 x 96450 / 95 = 101526.3 cycles ; T_ref / T_H = 1.3283"
checkr releases/R0538_Go_No_Go/docs/gate0_research.md "g1: Denise | 76,059 | 1.656 | 0.594 | **81,308 / 1.549**"
checkr releases/R0538_Go_No_Go/docs/gate0_research.md "g2: + Paula's output | 76,059 | 1.656 | 0.600 | 80,835 / 1.558"
checkr releases/R0538_Go_No_Go/docs/gate0_research.md "g3: + presentation | 76,370 | 1.649 | 0.654 | 76,775 / 1.640"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "**Each extra worker adds about 80-120 cycles**"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "**A core-to-core round trip costs 464-517 cycles (≈ 308-343 ns)**"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "| \`x_d\` p50 / p99 / max per window, ticks | 12-15 / 50-59 / 101-156 |"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "| **\`rl/rounds\` (64-B lines read per round)** | **13.75** pooled"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "| \`cpl_1 − OFF\` = \`X/line + C_1\` (the shadow's whole cost to core 0 at k = 1) | 731.4 | 733.0 |"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "| \`cpl_3 − OFF\` = \`X/line + C_3\` (k = 3) | 856.2 | 912.7 |"
checkr releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md "**\`lag\` = 0 everywhere.**"
checkr releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log "pmceid0=0x7FFF0F3F"
checkr releases/R0534_Substrate_Probe/tests/target/01-probe.log "[SUBSTRATE] el2: sctlr=0x0000000030C50830 hcr=0x0000000000000000 actlr=0x0000000000000000"
checkr releases/R0534_Substrate_Probe/tests/target/01-probe.log "[SUBSTRATE] cpuectlr=0x0000000000000040"
checkr releases/R0534_Substrate_Probe/tests/target/01-probe.log "[SUBSTRATE] l2ctlr=0x03002422"
checkr releases/R0539_SMP_Flip/R0539_SMP_Flip.md "*State of the Art* n(H)=28, *Capricorn One* n(H)=12"

echo "=== git facts about the Reference-era tree (section 6) ==="
checkg "the machine tree and headers at 40be259d equal the Reference's named commit 8aa205e5" diff --quiet 8aa205e5 40be259d -- src/machine include/aminds
checkg "R0517's 9e39f9f7 is the commit that changes the machine after 8aa205e5 and is in e9217bda's history" merge-base --is-ancestor 9e39f9f7 e9217bda
N=$((N+1)); if git -C "$ROOT" log --format=%h 8aa205e5..e9217bda -- src/machine include/aminds | LC_ALL=C /bin/grep -q 9e39f9f7; then echo "  [PASS] git log 8aa205e5..e9217bda -- src/machine include/aminds lists 9e39f9f7 (r0472-ref is after R0517)"; else echo "  [FAIL] 9e39f9f7 not listed"; FAIL=1; fi
N=$((N+1)); if git -C "$ROOT" log -1 --format=%s 8aa205e5 | LC_ALL=C /bin/grep -q -F "the 68000 takes the first open memory slot of either parity"; then echo "  [PASS] 8aa205e5's subject: the 68000 takes the first open memory slot of either parity"; else echo "  [FAIL] 8aa205e5's subject"; FAIL=1; fi
checkg "the Reference-era HAL prints throttled" grep -q throttled 40be259d -- src/hal/rpi4/main.c
checkg "the Reference-era HAL prints max_step_cck" grep -q max_step_cck 40be259d -- src/hal/rpi4/guest.c
checkgn "the Reference-era HAL has no pmu: status field" grep -q 'pmu:' 40be259d -- src/hal/rpi4
checkgn "the Reference-era HAL has no AMINDS_BOARD_HASH option" grep -q AMINDS_BOARD_HASH 40be259d -- src/hal/rpi4/CMakeLists.txt

echo "checks: $N"
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT"; else echo "QUOTATION CHECK FAILED"; fi
exit $FAIL
