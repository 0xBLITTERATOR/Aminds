#!/usr/bin/env bash
# R0534 — every passage the Gate 0 record and the specification quote from an
# Arm or Broadcom document must live in a committed excerpt that CONTAINS it
# (R0460's rule: "A quotation that does not grep is not a citation."). The
# excerpts are this directory's (cut from R0533's extractions of the same
# pinned PDFs) and R0533's (../../../R0533_SMP_Substrate_Gate0/docs/sources/).
# Also checks quotations of this repository's own files.
#
# Revision 2 (2026-10-08): the DDI 0487 Issue M.d excerpts (S5) are SHORT
# verbatim cuts (ddi0487_md_*.txt) of a pdfminer extraction of the PDF the
# reader holds OUTSIDE the tree; the PDF is never committed. Page numbers in
# the excerpt headers are PDF page indices ([PDF page N]) and printed pages.
#
# Matching is done on FLATTENED text (newlines and runs of blanks -> one
# space; GATE0_RESEARCH_PROTOCOL A-iv-ter), with the excerpts' '#' header
# lines stripped first, so a check can only pass on the source's own words.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R33="$HERE/../../../R0533_SMP_Substrate_Gate0/docs/sources"
ROOT="$(cd "$HERE/../../../.." && pwd)"
FAIL=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
chk() {  # chk <dir> <file> <string>
    if flat "$1/$2" | LC_ALL=C /bin/grep -a -q -F -- "$3"; then
        echo "  [PASS] $2: \"$3\""
    else
        echo "  [FAIL] $2 does NOT contain: \"$3\""; FAIL=1
    fi
}
check()  { chk "$HERE" "$1" "$2"; }      # this release's excerpts
check33(){ chk "$R33" "$1" "$2"; }       # R0533's excerpts
checkr() {  # checkr <repo-relative file> <string>
    if flat_all "$ROOT/$1" | LC_ALL=C /bin/grep -a -q -F -- "$2"; then
        echo "  [PASS] $1: \"$2\""
    else
        echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1
    fi
}

echo "=== S1 Cortex-A72 TRM r0p3 (this release's excerpts) ==="
F=a72_trm_r0p3_ccsidr.txt
check $F "If CSSELR_EL1 indicates a cache that is not implemented, reading the Cache Size ID Register returns an UNKNOWN value."
check $F "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RO RO RO RO RO"
check $F "Returns 0b010 to indicate that the cache line size is 64"
check $F "32KB 0x701FE00A"
check $F "48KB 0x201FE012"
check $F "512KB 0x703FE07A"
check $F "1024KB 0x707FE07A"
check $F "2048KB 0x70FFE07A"
check $F "4096KB 0x71FFE07A"
check $F "Indicates the (number of sets in cache)"
F=a72_trm_r0p3_clidr.txt
check $F "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RO RO RO RO RO"
check $F "Unified cache."
check $F "Separate instruction and data caches."
check $F "[26:24] LoC Indicates the Level of Coherency for the cache hierarchy. This value is: 0b010"
F=a72_trm_r0p3_csselr.txt
check $F "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RW RW RW RW RW"
check $F "Banked for the Secure and Non-secure states."
check $F "Level 2."
check $F "Data or unified cache."
check $F "MSR CSSELR_EL1, <Xt>; Write Cache Size Selection Register"
F=a72_trm_r0p3_cbar_el1.txt
check $F "Holds the physical base address of the memory-mapped GIC CPU interface registers."
check $F "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RO RO RO RO RO"
check $F "MRS <Xt>, s3_1_c15_c3_0; Read EL1 Configuration Base Address Register"
check $F "[43:18] PERIPHBASE The primary input PERIPHBASE[43:18] determines the reset value"
check a72_trm_r0p3_gic_periphbase.txt "When the GICCDISABLE signal is tied HIGH, the PERIPHBASE[43:18] value can be read in the Configuration Base Address Register, to permit software to read the location of the GIC if it exists in the system external to the Cortex-A72 processor."
F=a72_trm_r0p3_cpuactlr_wfe_nop.txt
check $F "Executes WFE instruction as a NOP instruction. The possible values are:"
check $F "0 Executes WFE instruction as defined in the ARM® Architecture Reference Manual ARMv8. This is the reset value."
check a72_trm_r0p3_cpuactlr_encoding.txt "MRS <Xt>, S3_1_c15_c2_0; Read EL1 CPU Auxiliary Control Register"
F=a72_trm_r0p3_l2ctlr_el1.txt
check $F "Provides IMPLEMENTATION DEFINED control options for the L2 memory system and ECC/parity support."
check $F "RWaj RWaj RWak RW RW"
check $F "aj Write access if ACTLR_EL3.L2CTLR is 1 and ACTLR_EL2.L2CTLR is 1, or, ACTLR_EL3.L2CTLR is 1 and the Secure SCR.NS is 0."
check $F "ak Write access if ACTLR_EL3.L2CTLR is 1."
check $F "Number of processors present."
check $F "[2:0] L2 Data RAM latency"
check $F "MRS <Xt>, S3_1_c11_c0_2; Read L2 Control Register"
check a72_trm_r0p3_sctlr_el2_reset.txt "SCTLR_EL2 RW 0x30C50838"
check a72_trm_r0p3_cpuactlr_accessibility.txt "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RWat RWat RWau RW RW"
check a72_trm_r0p3_cpuactlr_accessibility.txt "au Write access if ACTLR_EL3.CPUACTLR is 1."
check a72_trm_r0p3_cpuactlr_accessibility.txt "at Write access if ACTLR_EL3.CPUACTLR is 1 and ACTLR_EL2.CPUACTLR is 1, or ACTLR_EL3.CPUACTLR is 1 and SCR.NS is 0."

echo "=== S1 (R0533's excerpts) ==="
F=a72_trm_r0p3_cpuectlr_smpen.txt
check33 $F "RWax RWax RWay RW RW"
check33 $F "ax Write access if ACTLR_EL3.CPUECTLR is 1 and ACTLR_EL2.CPUECTLR is 1, or ACTLR_EL3.CPUECTLR is 1 and SCR.NS is 0."
check33 $F "ay Write access if ACTLR_EL3.CPUECTLR is 1."
check33 $F "MRS <Xt>, S3_1_c15_c2_1; Read EL1 CPU Extended Control Register"
check33 $F "0 requests, disables instruction prefetch."
check33 $F "16 requests."
check33 $F "Disables receiving of instruction cache and TLB maintenance operations. This is the reset value."
F=a72_trm_r0p3_actlr_el3.txt
check33 $F "The register is not accessible from a lower Exception level. This is the reset value."
check33 a72_trm_r0p3_actlr_el2.txt "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - - - RW RW RW"
check33 a72_trm_r0p3_cptr_el2.txt "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - - - RW RW RW"
check33 a72_trm_r0p3_cpacr_el1.txt "EL0 EL1(NS) EL1(S) EL2 EL3(SCR.NS = 1) EL3(SCR.NS = 0) - RW RW RW RW RW"
check33 a72_trm_r0p3_cptr_el3.txt "Access to CPACR_EL1 is not trapped. This is the reset value."
check33 a72_trm_r0p3_cptr_el3.txt "Traps direct access to CPACR_EL1 from EL1 to EL3."
check33 a72_trm_r0p3_register_reset_values.txt "0x410FD083"
check33 a72_trm_r0p3_register_reset_values.txt "CPUECTLR_EL1ag RW 0x0000 001B 0000 0000"
check33 a72_trm_r0p3_register_reset_values.txt "CPUACTLR_EL1 RW 0x0000 0000 0000 0000"
check33 a72_trm_r0p3_midr_mpidr.txt "Indicates the core number in the Cortex-A72 processor."
check33 a72_trm_r0p3_hcr_el2_imo_twe.txt "WFE instruction is not trapped."
check33 a72_trm_r0p3_hcr_el2_imo_twe.txt "Physical IRQ while executing at Exception levels lower than EL2 are not taken at EL2."

echo "=== S5 Arm Architecture Reference Manual DDI 0487 Issue M.d (short excerpts; the PDF is held outside the tree) ==="
F=ddi0487_md_cntpct_el0_el2_read.txt
check $F "elsif PSTATE.EL == EL2 then X{64}(t) = PhysicalCountInt(); elsif PSTATE.EL == EL3 then X{64}(t) = PhysicalCountInt();"
F=ddi0487_md_cntfrq_el0_el2_read.txt
check $F "elsif PSTATE.EL == EL2 then X{64}(t) = CNTFRQ_EL0(); elsif PSTATE.EL == EL3 then"
F=ddi0487_md_hcr_sctlr_el2_mrs.txt
check $F "elsif PSTATE.EL == EL2 then X{64}(t) = HCR_EL2(); elsif PSTATE.EL == EL3 then"
check $F "elsif PSTATE.EL == EL2 then X{64}(t) = SCTLR_EL2(); elsif PSTATE.EL == EL3 then"
F=ddi0487_md_cptr_el3_tcpac.txt
check $F "TCPAC, bit [31] Traps all of the following to EL3, from both Execution states and any Security state."
check $F "EL2 accesses to CPTR_EL2, reported using EC syndrome value 0x18, or HCPTR, reported using EC syndrome value 0x03."
check $F "EL2 and EL1 accesses to CPACR_EL1 reported using EC syndrome value 0x18, or CPACR reported using EC syndrome value 0x03."
check $F "EL2 accesses to the CPTR_EL2 or HCPTR, and EL2 and EL1 accesses to the CPACR_EL1 or CPACR, are trapped to EL3, unless they are trapped by CPTR_EL2.TCPAC."
check $F "On a Warm reset, this field resets to an architecturally UNKNOWN value."
F=ddi0487_md_cptr_el2_mrs.txt
check $F "MRS <Xt>, CPTR_EL2 elsif PSTATE.EL == EL2 then if HaveEL(EL3) && CPTR_EL3().TCPAC == '1' then"
check $F "AArch64_SystemAccessTrap(EL3, 0x18);"
F=ddi0487_md_cpacr_el1_mrs.txt
check $F "elsif PSTATE.EL == EL2 then if HaveEL(EL3) && CPTR_EL3().TCPAC == '1' then"
check $F "AArch64_SystemAccessTrap(EL3, 0x18);"
F=ddi0487_md_hcr_el2_tidcp.txt
check $F "TIDCP, bit [20] Trap IMPLEMENTATION DEFINED functionality. Traps EL1 accesses to the encodings reserved for IMPLEMENTATION DEFINED functionality to EL2, when EL2 is enabled in the current Security state as follows:"
check $F "IMPLEMENTATION DEFINED System registers, which are accessed using MRS and MSR with the S3_<op1>_<Cn>_<Cm>_<op2> register name, and are reported using EC syndrome 0x18."
F=ddi0487_md_external_abort_target_el.txt
check $F "The default target Exception level for synchronous External abort exceptions taken to AArch64 state is:"
check $F "EL2, if taken from EL2."
check $F "If EL3 is implemented and SCR_EL3.EA is 0b1, then the target Exception level for all SError exceptions and synchronous External abort exceptions is EL3."

echo "=== S2a GIC-400 TRM and S2b GICv2 specification ==="
check33 gic400_ddi0471b_register_map.txt "0x1000-0x1FFF Distributor"
check33 gic400_ddi0471b_register_map.txt "0x2000-0x3FFF CPU interfaces"
check33 gic400_ddi0471b_distributor_summary.txt "0x0200143B"
check33 gic400_ddi0471b_cpu_interface_summary.txt "0x0202143B"
check33 gic400_ddi0471b_cpu_interface_summary.txt "0x00FC GICC_IIDR RO 0x0202143B"
check33 gic400_ddi0471b_revisions_iidr.txt "ID register value changed"
F=gicv2_ihi0048bb_gicd_typer.txt
check $F "No usage constraints."
check $F "CPUNumber Indicates the number of implemented CPU interfaces."
check $F "Indicates the number of implemented CPU interfaces."
check $F "If ITLinesNumber=N, the maximum number of interrupts is 32(N+1)."
check $F "SecurityExtn Indicates whether the GIC implements the Security Extensions."
check gicv2_ihi0048bb_gicd_iidr.txt "No usage constraints."
check gicv2_ihi0048bb_gicd_iidr.txt "[19:16] Variant"
check gicv2_ihi0048bb_gicc_iidr.txt "No usage constraints."
check gicv2_ihi0048bb_gicc_iidr.txt "0x2 for GICv2."
check gicv2_ihi0048bb_gicc_iidr.txt "For an ARM implementation, the value of this field is 0x43B."
check gicv2_ihi0048bb_gicc_iar_read.txt "This read of the GICC_IAR always acknowledges the highest priority pending interrupt for the processor performing the read."
check33 gicv2_ihi0048bb_gicd_ctlr.txt "this bit controls only the forwarding of Group 1 interrupts"
check33 gicv2_ihi0048bb_gicc_ctlr.txt "the Non-secure copy of the register can control only Group 1 interrupts."

echo "=== S4 BCM2711 ARM Peripherals ==="
check bcm2711_1.2.1_low_peripherals.txt "There’s also a \"Low Peripherals\" mode which modifies the ARM’s view of the peripheral addresses."
check bcm2711_1.2.4_low_peripheral_fe.txt "visible to the ARM at 0x0_FEnn_nnnn if Low Peripheral mode is enabled."
check33 bcm2711_6.5.1_6.5.2_gic_armlocal_base.txt "If Low Peripheral mode is enabled this base address becomes 0xff840000."
check33 bcm2711_6.5.1_6.5.2_gic_armlocal_base.txt "NUM_CPUS=4"
check33 bcm2711_6.5.1_6.5.2_gic_armlocal_base.txt "NUM_SPIS=192"
check33 bcm2711_6.1_6.3_interrupt_controllers.txt "The BCM2711 contains an ARM GIC-400 interrupt controller, which is enabled by default."

echo "=== this repository ==="
checkr src/hal/rpi4/uart0.c "#define UART0_BASE 0xFE201000u"
checkr src/hal/rpi4/mmu.c "above it is MMIO and MUST be Device-nGnRnE."
checkr src/hal/rpi4/mmu.h "#define MMU_DEVICE_BASE 0xFE000000u"
checkr src/hal/rpi4/link.ld "16 KiB stack, core 0 only - no other core reaches C code"
checkr src/hal/rpi4/boot.S "1-3 are independently re-checked and parked here via MPIDR_EL1"
checkr src/hal/rpi4/boot.S "unreachable once we have dropped."
checkr src/hal/rpi4/boot.S "no C function may run before it."
checkr src/hal/rpi4/CMakeLists.txt "shipped kernel8.img is BYTE-IDENTICAL"
checkr src/hal/rpi4/CMakeLists.txt "R0510-B Gate 0: time ten 'set vsync' firmware calls at boot and print them (one UART line; nothing acts on it)"
checkr src/hal/rpi4/main.c "R0510-B Gate 0 PROBE (2026-10-02)"
checkr src/hal/rpi4/main.c "the IMAGE'S OWN NAME,"
checkr tests/check_pmu_confinement.sh "mdcr_el2"
checkr docs/adr/0008-bare-metal-bootstrap-hal-boundary.md "Every future piece of Raspberry Pi 4 platform-specific code (display,"
checkr docs/adr/0057-image-layout-policy.md "**Every shipped image prints a \`[PMU]\` block on its console**, Kickstart"
checkr docs/adr/0057-image-layout-policy.md "That is a visible change to what the reconstructed machine emits, decided for measurement reasons, and it is put to Francesco as a convention rather than arriving as a consequence of D5."
checkr docs/adr/0057-image-layout-policy.md "new console output, decided for measurement reasons, exactly D6.0's class."
checkr Aminds_Development_Manifest_v2.1.md "observation must not modify execution behavior;"
checkr Aminds_Development_Manifest_v2.1.md "The machine must remain deterministic with or without diagnostic tools enabled."
checkr Aminds_Development_Manifest_v2.1.md "Diagnostic capabilities must never become dependencies of the emulation core."
checkr Aminds_Development_Manifest_v2.1.md "Minor corrections that do not change architectural behavior may be included within an active release only if explicitly approved."
checkr PLATFORM_INPUT_MILESTONE_STATE.md "riduci al minimo le evidenze di boot"
checkr docs/guides/CONCURRENT_RELEASE_PROTOCOL.md "Gates 0, 1, and 5"
checkr docs/guides/CONCURRENT_RELEASE_PROTOCOL.md "stay on Sonnet even in an escalated release"
checkr docs/adr/0073-smp-substrate-sources.md "(3) S3, its terms: read and cited at a pin, **never copied** into the tree"
checkr docs/adr/0073-smp-substrate-sources.md "the firmware's closed binaries, QEMU, and any Arm document other than those named, **each needs asking**"
checkr SMP_SUBSTRATE_MILESTONE_STATE.md "Every step passes the Reference build's host verification"
checkr src/hal/rpi4/boot.S "orr x0, x0, #(1 << 31) /* HCR_EL2.RW */"
checkr src/hal/rpi4/boot.S "amending ADR-0008"
checkr SMP_SUBSTRATE_MILESTONE_STATE.md "a new boot path, per-core stacks, vector tables, the coherency and interrupt configuration are architecture; each is an ADR with a blind Gate 2 and Francesco's ratification before code (§6.3)."
checkr releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md "the words at \`0xd8\`–\`0xff\`"
checkr releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md "where both texts agree it is readable."
checkr src/hal/rpi4/uart0.c "/* 2. GPIO14/GPIO15 -> ALT0. */"
checkr src/hal/rpi4/main.c "uart0_init();"

if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT"; else echo "SOME QUOTATIONS ABSENT"; fi
exit $FAIL
