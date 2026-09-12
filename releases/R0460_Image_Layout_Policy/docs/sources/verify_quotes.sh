#!/usr/bin/env bash
# R0460 — every passage the Gate 0 record quotes must live in a committed
# excerpt that CONTAINS it. Installed after Gate 2 attempt 1's B-1, where
# four of five excerpts landed a page away from their target and the record
# quoted passages none of them carried. A quotation that does not grep is
# not a citation.
set -u
cd "$(dirname "${BASH_SOURCE[0]}")"
FAIL=0
check() {  # check <file> <string>
    # Comment lines are stripped first: a check must match the SOURCE's own
    # text, never this repository's annotation of it. Without that, a file
    # whose header names a register it does not quote reports PASS on its
    # own comment (attempt 3's C-2).
    if LC_ALL=C /bin/grep -a -v '^#' "$1" | LC_ALL=C /bin/grep -a -q -F "$2"; then
        echo "  [PASS] $1: \"$2\""
    else
        echo "  [FAIL] $1 does NOT contain: \"$2\""
        FAIL=1
    fi
}
F=a72_trm_r0p3_fetch_unit.txt
check $F "The instruction fetch unit fetches instructions from L1 instruction cache"
check $F "48KB 3-way set-associative cache with a 64-byte cache line"
check $F "Static branch predictor"
F=a72_trm_r0p3_L1_memory_system.txt
check $F "48KB 3-way set-associative instruction cache"
check $F "Fixed line length of 64 bytes"
check $F "Physically-indexed and physically-tagged (PIPT)"
check $F "32KB 2-way set-associative data cache"
check $F "Least Recently Used (LRU)"
F=a72_trm_r0p3_program_flow_prediction.txt
check $F "A Branch Target Buffer (BTB) to identify branches"
check $F "Indirect predictor"
check $F "Return stack"
F=a72_trm_r0p3_pmu_events.txt
for m in L1I_CACHE_REFILL L1I_TLB_REFILL L1D_CACHE_REFILL L1D_CACHE INST_RETIRED \
         BR_MIS_PRED CPU_CYCLES BR_PRED L1I_CACHE L2D_CACHE_REFILL \
         TTBR_WRITE_RETIRED BUS_CYCLES CHAIN L1D_CACHE_LD \
         0x01 0x03 0x08 0x10 0x11 0x12 0x14 0x17 0x1C 0x1E 0x40; do
    check $F "$m"
done
check a72_trm_r0p3_pmu_counters_and_access.txt "The processor PMU provides six counters"
check a72_trm_r0p3_pmu_register_widths.txt "RW 32-bit Performance Monitors Event Count Registers"
check a72_trm_r0p3_pmu_register_widths.txt "PMOVSCLR_EL0"
check a72_trm_r0p3_pmu_register_widths.txt "RW 32-bit Performance Monitors Overflow Flag Status Register"
check a72_trm_r0p3_mdcr_el2_hpmn.txt "Defines the number of Performance Monitors counters that are accessible from Non-"
check a72_trm_r0p3_pmceid.txt "PMCEID0_EL0"
check a72_trm_r0p3_pmcr_el0_lc.txt "Long cycle count enable"
check a72_trm_r0p3_pmcr_el0_lc.txt "Overflow on increment that changes PMCCNTR_EL0[63] from 1 to 0"
check toolchain_alignment_defaults.txt "16"
check gcc_optimize_options_quotations.txt "Align the start of functions to the next power-of-two greater than or"
check gcc_optimize_options_quotations.txt ".text.hot for most"
check a72_trm_r0p3_pmcr_el0_accessibility.txt "The accessibility of the PMCR_EL0 by Exception level"
check a72_trm_r0p3_mdcr_el2_tpm.txt "Trap Performance Monitors accesses"
check a72_trm_r0p3_mdcr_el2_tpm.txt "This is the reset value"
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT"; else echo "SOME QUOTATIONS ABSENT"; fi
exit $FAIL
