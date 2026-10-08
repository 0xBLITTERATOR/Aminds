#!/usr/bin/env bash
# R0533 — the firmware stub (S3) is CITED AT A PIN, NEVER COPIED (ADR-0073 S3,
# ratified 2026-10-08). No line of it is stored in this repository. This
# script checks a LOCAL copy obtained by the reader against the pin, then
# checks that every fragment the Gate 0 record quotes from it is present.
#
#   usage: verify_stub_pin.sh <armstub8.S> <Makefile> [<boot.adoc> <legacy_boot.adoc>]
#
# Obtain them (outside the repository) with:
#   C=439b6198a9b340de5998dd14a26a0d9d38a6bcac
#   curl -O https://raw.githubusercontent.com/raspberrypi/tools/$C/armstubs/armstub8.S
#   curl -O https://raw.githubusercontent.com/raspberrypi/tools/$C/armstubs/Makefile
# and, for S7 (NOT ADMITTED; context only, Q1), at commit
#   D=48c5036e9dee0d5edda9c4bca253e70cb8243764 of raspberrypi/documentation:
#   documentation/asciidoc/computers/config_txt/boot.adoc
#   documentation/asciidoc/computers/legacy_config_txt/boot.adoc
# The files are untrusted data: this script only hashes and greps them.
set -u
[ $# -ge 2 ] || { echo "usage: $0 <armstub8.S> <Makefile> [<boot.adoc> <legacy_boot.adoc>]"; exit 2; }
FAIL=0
pin() {  # pin <file> <sha256>
    got=$(sha256sum "$1" | cut -d' ' -f1)
    if [ "$got" = "$2" ]; then echo "  [PASS] sha256 $1"; else echo "  [FAIL] sha256 $1 = $got, pinned $2"; FAIL=1; fi
}
has() {  # has <file> <fragment>   (tabs and blank runs flattened)
    if tr '\n\t' '  ' < "$1" | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then
        echo "  [PASS] $(basename "$1"): \"$2\""
    else
        echo "  [FAIL] $(basename "$1") does NOT contain: \"$2\""; FAIL=1
    fi
}
S=$1; M=$2
pin "$S" a8b323ec705e12d4dbfe8140cc935e30c6028f927a732c7d32928a9a57ccc09a
pin "$M" d81b2c964dbec67df084d32065059e3a108d8587184f4f3afbfac7835e6ae945
has "$S" "Copyright (c) 2016-2019 Raspberry Pi (Trading) Ltd."
has "$S" "Copyright (c) 2016 Stephen Warren"
has "$S" "Redistribution and use in source and binary forms, with or without"
has "$S" "modification, are permitted provided that the following conditions are met"
has "$S" "#define GIC_DISTB 0xff841000"
has "$S" "#define GIC_CPUB 0xff842000"
has "$S" "#define OSC_FREQ 54000000"
has "$S" "(BIT(0) | BIT(1) | BIT(4) | BIT(5) | BIT(6))"
has "$S" "#define CPUECTLR_EL1_SMPEN BIT(6)"
has "$S" "(SPSR_EL3_D | SPSR_EL3_A | SPSR_EL3_I | SPSR_EL3_F | SPSR_EL3_MODE_EL2H)"
has "$S" "#define IT_NR 0x8"
has "$S" "/* Enable FP/SIMD */ /* Bit 10 (TFP) is set to 0 */ msr CPTR_EL3, xzr"
has "$S" "msr ACTLR_EL3, x0"
has "$S" "mov x0, #CPUECTLR_EL1_SMPEN msr CPUECTLR_EL1, x0"
has "$S" "#ifdef GIC bl setup_gic #endif"
has "$S" "LE, no WXN/I/SA/C/A/M"
has "$S" "ldr x0, =0x30c50830 msr SCTLR_EL2, x0"
has "$S" "mrs x6, MPIDR_EL1 and x6, x6, #0x3 cbz x6, primary_cpu"
has "$S" "adr x5, spin_cpu0 secondary_spin: wfe ldr x4, [x5, x6, lsl #3] cbz x4, secondary_spin mov x0, #0 b boot_kernel"
has "$S" "mov x1, #0 mov x2, #0 mov x3, #0 br x4"
has "$S" ".org 0xd8 .globl spin_cpu0"
has "$S" ".org 0xe0 .globl spin_cpu1"
has "$S" ".org 0xe8 .globl spin_cpu2"
has "$S" ".org 0xf0 .globl spin_cpu3"
has "$S" "FW clears the next 8 bytes after reading the initial value, leaving # the location suitable for use as spin_cpu3"
has "$S" "Called from secure mode - set all interrupts to group 1 and enable."
has "$S" "b.eq 2f // primary core"
has "$S" "Enable group 0 and 1 IRQs from distributor"
has "$S" "mov w0, #0x1e7 str w0, [x1, #GICC_CTRLR]"
has "$S" "mov w0, #0xff str w0, [x1, #GICC_PMR]"
has "$S" "group 1 all the things"
has "$M" "%8-gic.o: %8.S \$(CC8) -DGIC=1 -DBCM2711=1 -c \$< -o \$@"
has "$M" "--section-start=.text=0"
has "$M" "static const unsigned armstub8_gic[] = {"
if [ $# -ge 4 ]; then
    echo "--- S7 (not admitted; context only) ---"
    pin "$3" d0348cc8df9e117c037ff5b68e5e9cf04001d46993ff6c9a701269bf075655ce
    pin "$4" 89f471a14be1243320220c5a6114998e961263561c88db42c6e75b5f7aa8de68
    has "$3" "The default Arm stub is stored in firmware and is selected automatically based on the Raspberry Pi model and various settings."
    has "$4" "The default value is \`1\`."
    has "$4" "64-bit kernels to address \`0x200000\`"
fi
if [ "$FAIL" -eq 0 ]; then echo "STUB PIN AND QUOTATIONS VERIFIED"; else echo "STUB CHECK FAILED"; fi
exit $FAIL
