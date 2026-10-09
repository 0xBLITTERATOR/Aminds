#!/usr/bin/env bash
# R0535 Gate 0 - the stub fragments this record quotes BEYOND R0534's verify_stub_fragments_fc0e73c.sh.
# The stub is raspberrypi/tools fc0e73c13865450e95edd046200e42a6e52d8256 armstubs/armstub8.S (ADR-0073
# Addendum A2, 2026-10-09). CITED AT A PIN, NEVER COPIED (ADR-0073 S3): no line of it is stored in the tree;
# this checks a LOCAL copy the reader fetched. Hypothesis-grade (S3) until a released core is observed.
#
#   usage: verify_stub_fc0e73c_r0535.sh <armstub8.S>
#   C=fc0e73c13865450e95edd046200e42a6e52d8256
#   curl -O https://raw.githubusercontent.com/raspberrypi/tools/$C/armstubs/armstub8.S
# Also run ../../../R0534_Substrate_Probe/docs/sources/verify_stub_fragments_fc0e73c.sh on the same copy
# (the spin table, the secondary loop, CPUECTLR/ACTLR/L2CTLR/CPTR_EL3 writes, the GIC setup).
set -u
[ $# -ge 1 ] || { echo "usage: $0 <armstub8.S>"; exit 2; }
FAIL=0; S=$1
got=$(sha256sum "$S" | cut -d' ' -f1)
if [ "$got" = af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8 ]; then echo "  [PASS] sha256 armstub8.S (fc0e73c)"; else echo "  [FAIL] sha256 $got"; FAIL=1; fi
has() {
    if tr '\n\t' '  ' < "$S" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$1"; then echo "  [PASS] \"$1\""; else echo "  [FAIL] absent: \"$1\""; FAIL=1; fi
}
lacks() {
    if tr '\n\t' '  ' < "$S" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$1"; then echo "  [FAIL] present: \"$1\""; FAIL=1; else echo "  [PASS] absent as stated: \"$1\""; fi
}
has "#define SCR_VAL \\ (SCR_RW | SCR_HCE | SCR_SMD | SCR_RES1_5 | SCR_RES1_4 | SCR_NS)"
has "#define SCR_HCE BIT(8)"
has "#define SPSR_EL3_VAL \\ (SPSR_EL3_D | SPSR_EL3_A | SPSR_EL3_I | SPSR_EL3_F | SPSR_EL3_MODE_EL2H)"
has "/* Set up CNTVOFF_EL2 */ msr CNTVOFF_EL2, xzr"
has "#ifdef GIC bl setup_gic #endif"
has "msr SCTLR_EL2, x0 /* Switch to EL2 */ mov x0, #SPSR_EL3_VAL msr spsr_el3, x0 adr x0, in_el2 msr elr_el3, x0 eret in_el2:"
has "primary_cpu: ldr w4, kernel_entry32 ldr w0, dtb_ptr32"
has ".org 0xfc .globl kernel_entry32"
# Gate 1 additions (ADR-0074 Context 2, D2): the release path the specification relies on
has "secondary_spin: wfe ldr x4, [x5, x6, lsl #3] cbz x4, secondary_spin mov x0, #0 b boot_kernel"
has "boot_kernel: mov x1, #0 mov x2, #0 mov x3, #0 br x4"
has "mov x0, #0x33ff msr CPTR_EL3, x0"
has ".org 0xd8 .globl spin_cpu0 spin_cpu0: .quad 0 .org 0xe0 .globl spin_cpu1 spin_cpu1: .quad 0 .org 0xe8 .globl spin_cpu2 spin_cpu2: .quad 0"
# Revision 2 (C6, C7, C12): the SCR_EL3 write, the spin_cpu3 overlay, the per-core GIC CPU interface
has "mov x0, #SCR_VAL msr SCR_EL3, x0"
has "spin_cpu3: # Shared with next two symbols/.word # FW clears the next 8 bytes after reading the initial value, leaving # the location suitable for use as spin_cpu3 .org 0xf0 .globl stub_magic stub_magic: .word 0x5afe570b .org 0xf4 .globl stub_version stub_version: .word 0"
has "mov w0, #0x1e7 str w0, [x1, #GICC_CTRLR] // Enable group 1 IRQs from CPU interface"
lacks "SCR_IRQ"
lacks "SCR_EA"
lacks "HCR_EL2"
lacks "SP_EL2"
lacks "VBAR_EL3"
if [ "$FAIL" -eq 0 ]; then echo "R0535 STUB FRAGMENTS VERIFIED"; else echo "R0535 STUB FRAGMENT CHECK FAILED"; fi
exit $FAIL
