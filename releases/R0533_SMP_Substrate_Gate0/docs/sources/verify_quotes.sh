#!/usr/bin/env bash
# R0533 — every passage the Gate 0 record quotes from an Arm or Broadcom
# document must live in a committed excerpt that CONTAINS it (R0460's rule:
# "A quotation that does not grep is not a citation."). Also checks the
# record's quotations of this repository's own files.
#
# Matching is done on FLATTENED text (newlines and runs of blanks -> one
# space; GATE0_RESEARCH_PROTOCOL A-iv-ter), with the excerpts' '#' header
# lines stripped first, so a check can only pass on the source's own words.
# A quotation the record writes with an ellipsis is checked part by part.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
FAIL=0
flat() {  # flat <file> : the file's text without '#' lines, flattened
    LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '
}
flat_all() {  # flat_all <file> : the whole file flattened (repository files)
    tr '\n\t' '  ' < "$1" | tr -s ' '
}
check() {  # check <file> <string>  (excerpt in this directory)
    if flat "$HERE/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then
        echo "  [PASS] $1: \"$2\""
    else
        echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1
    fi
}
checkr() {  # checkr <repo-relative file> <string>
    if flat_all "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then
        echo "  [PASS] $1: \"$2\""
    else
        echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1
    fi
}

echo "=== S1 Cortex-A72 TRM r0p3 ==="
F=a72_trm_r0p3_identification.txt
check $F "Revision: r0p3"
check $F "ARM 100095_0003_06_en"
check $F "Second release for r0p3."
F=a72_trm_r0p3_cpuectlr_smpen.txt
check $F "Enables the processor to receive instruction cache and TLB maintenance operations broadcast from other processors in the cluster."
check $F "Disables receiving of instruction cache and TLB maintenance operations. This is the reset value."
check $F "This bit has no impact on data cache maintenance operations."
check $F "the L1 data cache and L2 cache are always coherent"
check $F "regardless of the value of the SMPEN bit"
check $F "You must set this bit before enabling the caches and MMU, or performing any cache and TLB maintenance operations."
check $F "ax Write access if ACTLR_EL3.CPUECTLR is 1 and ACTLR_EL2.CPUECTLR is 1, or ACTLR_EL3.CPUECTLR is 1 and SCR.NS is 0."
check $F "ay Write access if ACTLR_EL3.CPUECTLR is 1."
check $F "RWax RWax RWay RW RW"
check $F "MSR S3_1_c15_c2_1, <Xt>; Write EL1 CPU Extended Control Register"
check $F "L2 instruction fetch prefetch distance"
check $F "L2 load data prefetch distance"
check $F "0 requests, disables instruction prefetch."
check $F "16 requests."
check a72_trm_r0p3_mmu_enable_smpen.txt "You must set CPUECTLR.SMPEN to 1 before the caches and MMU are enabled, or any instruction cache or TLB maintenance operations are performed."
F=a72_trm_r0p3_actlr_el3.txt
check $F "The register is not accessible from a lower Exception level. This is the reset value."
check $F "The register is accessible from a lower Exception level."
F=a72_trm_r0p3_actlr_el2.txt
check $F "Controls access to IMPLEMENTATION DEFINED registers in Non-secure EL1."
check $F "The register is not accessible from Non-secure EL1"
check $F "CPUECTLR access control"
F=a72_trm_r0p3_register_reset_values.txt
check $F "0x410FD083"
check $F "CPTR_EL3 RW 0x00000400"
check $F "0x000033FF"
check $F "ACTLR_EL2 RW 0x00000000"
check $F "ACTLR_EL3 RW 0x00000000"
check $F "CPUECTLR_EL1ag RW 0x0000 001B 0000 0000"
F=a72_trm_r0p3_midr_mpidr.txt
check $F "0x41 ARM Limited."
check $F "0xD08 Cortex-A72 processor."
check $F "Minor revision number."
check $F "Indicates the core number in the Cortex-A72 processor."
F=a72_trm_r0p3_cpacr_el1.txt
check $F "Trap any instruction in EL0 or EL1 that use registers associated with floating-point and Advanced SIMD execution. The reset value is 0b00."
check $F "0b11 No instructions are trapped."
check $F "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RW RW RW RW RW"
F=a72_trm_r0p3_cptr_el2.txt
check $F "Instructions are not trapped. This is the reset value."
check $F "Access to CPACR is not trapped. This is the reset value."
check a72_trm_r0p3_cptr_el3.txt "Instructions that access registers associated with floating-point and Advanced SIMD execution are trapped. This is the reset value."
F=a72_trm_r0p3_hcr_el2_imo_twe.txt
check $F "Physical IRQ while executing at Exception levels lower than EL2 are not taken at EL2."
check $F "WFE instruction is not trapped."
F=a72_trm_r0p3_l1_coherence_sync.txt
check $F "All memory requests for pages that are marked as Inner Shareable in the page tables and are Write-Back Cacheable, regardless of allocation policy, are coherent in all the caches that comprise the inner domain."
check $F "At a minimum, this includes the L1 data cache of the executing core, the L2 cache, and all other L1 data caches in the processor."
check $F "No code must assume that Non-shareable pages are incoherent among the caches."
check $F "When you disable the cache, all Write-Back Cacheable requests do not look up the L1 data cache. L1 cache still services the snoops from the L2 cache."
check $F "If synchronization primitives are used for memory pages that are Device, or Inner-Shareable Normal Non-cacheable, a global monitor must be provided in the interconnect."
check $F "the external monitor on AXI is not used"
check a72_trm_r0p3_l2_cache_coherency.txt "The L2 memory system contains a Snoop Tag array that is a duplicate copy of each of the L1 data cache directories."
F=a72_trm_r0p3_wfe_sev.txt
check $F "When any of the cores in the processor executes an SEV instruction, an event is signaled to all the cores in the processor"
check $F "The WFE instruction ensures that all explicit memory accesses occurred before the WFE instruction in program order, have completed."
check $F "for information about the various WFE wake-up events"
check a72_trm_r0p3_core_powerdown_powerup.txt "7. Clear the CPUECTLR.SMPEN bit."
F=a72_trm_r0p3_memory_arrays_reset.txt
check $F "During a core reset, the following memory arrays in the core are invalidated:"
check $F "L1 instruction and data caches."
check $F "during a powerup reset"
F=a72_trm_r0p3_gic_cpu_interface_bypass.txt
check $F "as described in the Generic Interrupt Controller (GICv3) architecture"
check $F "When using an external standalone interrupt controller such as the ARM GIC-400"
check $F "you must set the GICCDISABLE signal HIGH"
check a72_trm_r0p3_per_core_pmu_map.txt "Core 1 PMU"

echo "=== S2a GIC-400 TRM (DDI 0471B) ==="
F=gic400_ddi0471b_identification.txt
check $F "Revision: r0p1"
check $F "ARM DDI 0471B (ID081812)"
check $F "First release for r0p1"
F=gic400_ddi0471b_revisions_iidr.txt
check $F "ID register value changed"
check $F "0x0200143B"
check $F "0x0202143B"
F=gic400_ddi0471b_distributor_summary.txt
check $F "SGIs are always enabled"
check $F "SGIs are Group 0 on reset, so the reset value for Non-secure reads is 0x00000000"
check $F "This register is only accessible from a Secure access."
check $F "GICD_SGIR"
F=gic400_ddi0471b_register_map.txt
check $F "0x1000-0x1FFF Distributor"
check $F "0x2000-0x3FFF CPU interfaces"
check $F "are only accessible by Secure accesses"
F=gic400_ddi0471b_cpu_interface_summary.txt
check $F "GICC_IAR"
check $F "GICC_EOIR"
check $F "0x0202143B"
check gic400_ddi0471b_about.txt "Using Group 0 interrupts as Secure interrupts, and Group 1 interrupts as Non-secure interrupts."

echo "=== S2b GIC architecture specification v2.0 (IHI 0048B.b) ==="
F=gicv2_ihi0048bb_identification.txt
check $F "ARM IHI 0048B.b (ID072613)"
check $F "a re-issue of issue B incorporating the updated Propriatary Notice"
F=gicv2_ihi0048bb_gicd_sgir.txt
check $F "Forward the interrupt to all CPU interfaces except that of the processor that requested the interrupt."
check $F "Any Non-secure write to the GICD_SGIR generates an SGI only if the specified SGI is programmed as Group 1, regardless of the value of bit[15] of the write."
check $F "GICD_IGROUPR0 is banked for each connected processor"
check gicv2_ihi0048bb_gicd_ctlr.txt "this bit controls only the forwarding of Group 1 interrupts"
F=gicv2_ihi0048bb_gicd_igroupr.txt
check $F "accessible by Secure accesses only. The register addresses are RAZ/WI to Non-secure accesses."
check $F "A register bit corresponding to an unimplemented interrupt is RAZ/WI."
F=gicv2_ihi0048bb_gicc_pmr.txt
check $F "Only interrupts with higher priority than the value in this register are signaled to the processor."
check $F "a Non-secure access to this register can only read or write a value that corresponds to the lower half of the priority range"
check gicv2_ihi0048bb_gicc_ctlr.txt "the Non-secure copy of the register can control only Group 1 interrupts."

echo "=== S4 BCM2711 ARM Peripherals ==="
check bcm2711_identification.txt "build-version: githash: cfcff44-clean"
F=bcm2711_6.1_6.3_interrupt_controllers.txt
check $F "interrupt controller is selected by default, but the legacy interrupt controller can be selected with a setting in config.txt"
check $F "refer to raspberrypi.com documentation for further details"
check $F "The BCM2711 contains an ARM GIC-400 interrupt controller, which is enabled by default."
check $F "ARM Mailbox IRQs"
check $F "SPI IDs 32-47"
F=bcm2711_6.5.1_6.5.2_gic_armlocal_base.txt
check $F "If Low Peripheral mode is enabled this base address becomes 0xff840000."
check $F "If Low Peripheral mode is enabled this base address becomes 0xff800000."
check $F "NUM_CPUS=4"
check $F "NUM_SPIS=192"
F=bcm2711_ch13_arm_mailboxes.txt
check $F "There are 16 ARM Mailboxes which can be used to send messages or signals between the ARM cores."
check $F "four per ARM core"
check $F "Mailboxes 4C to 4C+3 'belong' to core number C"
check $F "Each mailbox may raise an interrupt to its core when any bits in the 32-bit word are set to '1'"
check bcm2711_6.4_mailbox_irq_routing.txt "The sixteen ARM Mailbox interrupts are allocated so that four go to each core"
checkr releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_1.2.3_arm_physical_addresses.txt "1MB system L2 cache, which is used primarily by the GPU"

echo "=== this repository ==="
checkr releases/R0374_Target_Configuration/docs/gate0_arm_ground_truth.md "When the MMU is disabled, all memory accesses are treated as"
checkr releases/R0374_Target_Configuration/docs/gate0_arm_ground_truth.md "Device-nGnRnE memory type."
checkr releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md "The firmware's own stub already parks cores 1-3 in a spin-table wait loop"
checkr Aminds_Strategic_Roadmap_v2.1.md "A barrier alone is expected to cost well under a microsecond on this cluster [I, unmeasured] and would decide nothing by itself"
checkr Aminds_Strategic_Roadmap_v2.1.md "1/(1 − 0.27) ≈ 1.4× to 1/(1 − 0.33) ≈ 1.5×"
checkr Aminds_Strategic_Roadmap_v2.1.md "If it does not pay, the track stops here with an honest number."
checkr Aminds_Strategic_Roadmap_v2.1.md "whether the longest chain"
checkr Aminds_Strategic_Roadmap_v2.1.md "plus synchronisation beats the serial line"
checkr Aminds_Strategic_Roadmap_v2.1.md "the FPU and SIMD unit enabled on every core"
checkr Aminds_Strategic_Roadmap_v2.1.md "Integer SIMD reproduces the integer result"
checkr Aminds_Strategic_Roadmap_v2.1.md "an estimate and not a measurement"
checkr Aminds_Development_Manifest_v2.1.md "Inside a line the schedule has exactly one dependency: the bus process before Denise, pipelined; **no cross-core wait exists inside a line**"
checkr include/aminds/am_engine_profile.h "OFF BY DEFAULT, BYTE-IDENTICAL WHEN OFF"
checkr include/aminds/am_engine_profile.h "(9.000 cycles on * the A72, deterministic)"
checkr releases/R0499_Architecture_Decision/docs/architecture_decision.md "the \`wfe\` wake-up has no figure at all"
checkr DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md "the demo's heavy phase"
checkr docs/adr/0073-smp-substrate-sources.md "low words of RAM near \`0xd8\`"
checkr docs/adr/0073-smp-substrate-sources.md "Nothing else."
checkr src/hal/rpi4/link.ld "16 KiB stack, core 0 only - no other core reaches C code"
checkr src/hal/rpi4/mmu.c "one core running C"
checkr src/hal/rpi4/am_audio_rpi4.c "Today all of them run on Core 0 in one loop; a multicore build"
checkr releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log "[PMU] midr=0x410FD083"
checkr releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log "firmware entry EL=2"
checkr releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log "cntfrq=54000000"
checkr releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log "cycles=17863180392"
checkr releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log "host wall clock 11.851 s"
checkr releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot1_load.txt "fw=1779362425"

if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT"; else echo "SOME QUOTATIONS ABSENT"; fi
exit $FAIL
