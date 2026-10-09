#!/usr/bin/env bash
# R0534 follow-up (docs/stub_revision_search.md): the stub revision whose build matches all 15 digests of the
# board capture is raspberrypi/tools fc0e73c13865450e95edd046200e42a6e52d8256 (2020-09-24), armstubs/armstub8.S.
# CITED AT A PIN, NEVER COPIED (ADR-0073 S3): no line of it is stored here. This checks a LOCAL copy the reader fetched
# and that every short fragment R0535 may rely on is present.  Same terms as verify_stub_fragments.sh (R0534) and
# R0533's verify_stub_pin.sh, which stay as they are (they check 439b6198).
#
#   usage: verify_stub_fragments_fc0e73c.sh <armstub8.S>
#   C=fc0e73c13865450e95edd046200e42a6e52d8256
#   curl -O https://raw.githubusercontent.com/raspberrypi/tools/$C/armstubs/armstub8.S
set -u
[ $# -ge 1 ] || { echo "usage: $0 <armstub8.S>"; exit 2; }
FAIL=0; S=$1
got=$(sha256sum "$S" | cut -d' ' -f1)
if [ "$got" = af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8 ]; then echo "  [PASS] sha256 armstub8.S (fc0e73c)"; else echo "  [FAIL] sha256 $got"; FAIL=1; fi
has() {
    if tr '\n\t' '  ' < "$S" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$1"; then echo "  [PASS] \"$1\""; else echo "  [FAIL] absent: \"$1\""; FAIL=1; fi
}
has "All set bits below are res1; bit 10 (TFP) is set to 0 */ mov x0, #0x33ff msr CPTR_EL3, x0"
has "#define OSC_FREQ 54000000"
has "ldr x0, =0x30c50830"
has "mov x1, #0x22"
has "msr L2CTLR_EL1, x0"
has "(BIT(0) | BIT(1) | BIT(4) | BIT(5) | BIT(6))"
has "msr ACTLR_EL3, x0"
has "mov x0, #CPUECTLR_EL1_SMPEN msr CPUECTLR_EL1, x0"
has "mrs x6, MPIDR_EL1 and x6, x6, #0x3 cbz x6, primary_cpu"
has "adr x5, spin_cpu0 secondary_spin: wfe ldr x4, [x5, x6, lsl #3] cbz x4, secondary_spin mov x0, #0 b boot_kernel"
has "mov x1, #0 mov x2, #0 mov x3, #0 br x4"
has ".org 0xd8 .globl spin_cpu0"
has ".org 0xe0 .globl spin_cpu1"
has ".org 0xe8 .globl spin_cpu2"
has ".org 0xf0 .globl spin_cpu3"
has "FW clears the next 8 bytes after reading the initial value, leaving # the location suitable for use as spin_cpu3"
has "#define IT_NR 0x8"
has "mov w0, #0x1e7 str w0, [x1, #GICC_CTRLR]"
has "mov w0, #0xff str w0, [x1, #GICC_PMR]"
if [ "$FAIL" -eq 0 ]; then echo "FC0E73C FRAGMENTS VERIFIED"; else echo "FRAGMENT CHECK FAILED"; fi
exit $FAIL
