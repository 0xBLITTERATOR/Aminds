#!/usr/bin/env bash
# R0539 Gate 1 - the passages docs/adr_0078.md quotes from an Arm document live in a committed excerpt that CONTAINS them (R0460's rule: "A
# quotation that does not grep is not a citation."). Flattened text, '#' header lines stripped. R0533-R0535's excerpts are read from their own
# directories, never copied. Gate 0's own script (verify_quotes.sh) is not edited.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R34="$HERE/../../../R0534_Substrate_Probe/docs/sources"; R35="$HERE/../../../R0535_Secondary_Release/docs/sources"
FAIL=0; N=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
chk() { N=$((N+1)); if flat "$1/$2" | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $2: \"$3\""; else echo "  [FAIL] $2 does NOT contain: \"$3\""; FAIL=1; fi; }
chk "$HERE" ddi0487_md_d1_4_4_1_eret_context_sync.txt "If the Effective value of SCTLR_ELx.EOS is 1, the exception return is a Context synchronization event."
chk "$HERE" ddi0487_md_d1_4_4_1_eret_context_sync.txt "If the Effective value of SCTLR_ELx.EOS is 0, the exception return is not a Context synchronization event."
chk "$R35" ddi0487_md_cptr_el2_tfp.txt "This control does not cause execution of any instructions to be trapped."
chk "$R35" ddi0487_md_cptr_el2_tfp.txt "accesses to the following registers are trapped to EL2, reported using EC syndrome value 0x07"
chk "$R35" ddi0487_md_cpacr_el1_fpen.txt "This control does not cause execution of any instructions to be trapped."
chk "$R35" ddi0487_md_cpacr_el1_fpen.txt "Traps execution at EL1 and EL0 of instructions that access the Advanced SIMD and floating-point registers from both Execution states to EL1, reported using EC syndrome value 0x07"
chk "$R35" ddi0487_md_cpacr_el1_msr.txt "if EL2Enabled() && CPTR_EL2().TCPAC == '1' then"
chk "$R35" ddi0487_md_cpacr_el1_msr.txt "if HaveEL(EL3) && CPTR_EL3().TCPAC == '1' then"
chk "$R34" ddi0487_md_cptr_el3_tcpac.txt "EL2 accesses to CPTR_EL2, reported using EC syndrome value 0x18"
chk "$R34" ddi0487_md_cptr_el3_tcpac.txt "EL2 and EL1 accesses to CPACR_EL1 reported using EC syndrome value 0x18"
[ "${FAIL}" -eq 0 ] && echo "ALL QUOTATIONS PRESENT ($N)" || { echo "SOME QUOTATIONS MISSING"; exit 1; }
