#!/usr/bin/env bash
# R0534 — the firmware stub (ADR-0073 S3) is CITED AT A PIN, NEVER COPIED: no
# line of it is stored here. This script checks a LOCAL copy the reader
# fetched against R0533's pin, then that every fragment R0534's record quotes
# from it is present. Same terms as R0533's verify_stub_pin.sh.
#
#   usage: verify_stub_fragments.sh <armstub8.S>
#   C=439b6198a9b340de5998dd14a26a0d9d38a6bcac
#   curl -O https://raw.githubusercontent.com/raspberrypi/tools/$C/armstubs/armstub8.S
set -u
[ $# -ge 1 ] || { echo "usage: $0 <armstub8.S>"; exit 2; }
FAIL=0
S=$1
got=$(sha256sum "$S" | cut -d' ' -f1)
if [ "$got" = a8b323ec705e12d4dbfe8140cc935e30c6028f927a732c7d32928a9a57ccc09a ]; then echo "  [PASS] sha256 armstub8.S (R0533's pin)"; else echo "  [FAIL] sha256 $got"; FAIL=1; fi
has() {
    if tr '\n\t' '  ' < "$S" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$1"; then echo "  [PASS] \"$1\""; else echo "  [FAIL] absent: \"$1\""; FAIL=1; fi
}
has "ldr x0, =0x30c50830"
has "All set bits below are res1. LE, no WXN/I/SA/C/A/M"
has "mov x0, #CPUECTLR_EL1_SMPEN"
has "msr CPUECTLR_EL1, x0"
has "(BIT(0) | BIT(1) | BIT(4) | BIT(5) | BIT(6))"
has "msr ACTLR_EL3, x0"
has "Set L2 read/write cache latency to 3"
has "mrs x0, L2CTLR_EL1"
has "mov x1, #0x22"
has "msr L2CTLR_EL1, x0"
has "msr CPTR_EL3, xzr"
has "adr x5, spin_cpu0"
has "ldr x4, [x5, x6, lsl #3]"
has "cbz x4, secondary_spin"
has ".org 0xd8"
has ".org 0xe0"
has ".org 0xe8"
has ".org 0xf0"
has "FW clears the next 8 bytes after reading the initial value, leaving # the location suitable for use as spin_cpu3"
has ".word 0x5afe570b"
has "stub_version:"
has "dtb_ptr32:"
has "kernel_entry32:"
has "ldr w4, kernel_entry32"
has "ldr w0, dtb_ptr32"
has "bl setup_gic"
has "Enable group 0 and 1 IRQs from distributor"
has "#define GIC_DISTB 0xff841000"
has "#define GIC_CPUB 0xff842000"
has ".org 0x100"
has "#define SCR_NS BIT(0)"
has "(SCR_RW | SCR_HCE | SCR_SMD | SCR_RES1_5 | SCR_RES1_4 | SCR_NS)"
has "#define SPSR_EL3_MODE_EL2H 9"
# the SCR_EL3.EA bit (bit 3) is not named, hence not set, in SCR_VAL (revision 2: external aborts stay at EL2, DDI 0487 D20.4.4)
hasnot() {
    if tr '\n\t' '  ' < "$S" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$1"; then echo "  [FAIL] present, expected absent: \"$1\""; FAIL=1; else echo "  [PASS] absent: \"$1\""; fi
}
hasnot "SCR_EA"
if [ "$FAIL" -eq 0 ]; then echo "STUB PIN AND FRAGMENTS VERIFIED"; else echo "SOME FRAGMENTS ABSENT"; fi
exit $FAIL
