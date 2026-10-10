#!/usr/bin/env bash
# rpi4_fpsimd_filter.sh - R0539 (ADR-0078 D3.5). Reads `objdump -d` text on stdin and prints, one per line, every instruction that
# names an FP/SIMD register or whose mnemonic is on R0468's list. Prints nothing for a clean image. Exit status 0 either way: the
# caller tests for output (tools/check_rpi4_boot_image.sh does).
#
# WHY A RULE OVER OPERANDS. -mgeneral-regs-only keeps the compiler from emitting FP/SIMD, and until R0539 a stray FP/SIMD
# instruction trapped at run time because core 0's CPACR_EL1 was never configured. In an AMINDS_SMP image boot.S opens FPEN on
# core 0, so that trap is gone and this scan is the only guard for hand-written assembly. R0468's list (fmov fadd fsub fmul fdiv
# fcvt, and ldr/str of q/d/s, and dup of v) named a dozen shapes and passed movi, eor v, ld1, fcmp, scvtf, umov, ldp q and the
# rest. An FP/SIMD instruction cannot be written without an FP/SIMD register operand, so the rule is on the operand: a register
# token v/q/d/s/h/b 0-31, as a whole word, in the instruction columns only (3 and 4 of objdump's TAB-separated line: the address
# column is hexadecimal and is never read, R0463). Symbol annotations <...> and numeric immediates are removed first. mrs/msr of
# any system register (fpcr, fpsr, cpacr_el1, cptr_el2) has no such token and is not touched. The A72 has no SVE: z/p registers
# are outside the rule. R0468's list is kept as a second condition (a union), so nothing it caught is lost.
awk -F'\t' '
NF >= 3 {
    mn = $3
    ops = (NF >= 4) ? $4 : ""
    shown = mn (NF >= 4 ? "\t" $4 : "")
    gsub(/<[^>]*>/, "", ops)
    gsub(/#?-?0x[0-9a-fA-F]+/, "", ops)
    gsub(/#-?[0-9]+/, "", ops)
    if (mn ~ /^(fmov|fadd|fsub|fmul|fdiv|fcvt)([^A-Za-z0-9_]|$)/ ||
        shown ~ /(^|[^A-Za-z0-9_])(ldr|str)[[:space:]]+[qds][0-9]/ ||
        shown ~ /(^|[^A-Za-z0-9_])dup[[:space:]]+v[0-9]/ ||
        ops ~ /(^|[^A-Za-z0-9_.])[vqdshb]([0-9]|[12][0-9]|3[01])([^A-Za-z0-9_]|$)/) {
        print shown
    }
}'
