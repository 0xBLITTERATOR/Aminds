#!/usr/bin/env bash
# R0539 Gate 0 - every passage docs/gate0_research.md quotes from an Arm document lives in a committed excerpt that
# CONTAINS it, and every quoted line of the repository is present (R0460's rule: "A quotation that does not grep is
# not a citation."). Matching is done on FLATTENED text (newlines and runs of blanks -> one space; GATE0_RESEARCH_PROTOCOL
# A-iv-ter), with the excerpts' '#' header lines stripped first. Excerpts of R0533/R0534/R0535 are read from their own
# directories, never copied here.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R34="$HERE/../../../R0534_Substrate_Probe/docs/sources"
R35="$HERE/../../../R0535_Secondary_Release/docs/sources"
ROOT="$(cd "$HERE/../../../.." && pwd)"
FAIL=0; N=0
flat() { LC_ALL=C /bin/grep -a -v '^#' "$1" | tr '\n\t' '  ' | tr -s ' '; }
flat_all() { tr '\n\t' '  ' < "$1" | tr -s ' '; }
chk() { N=$((N+1)); if flat "$1/$2" | LC_ALL=C /bin/grep -a -q -F -- "$3"; then echo "  [PASS] $2: \"$3\""; else echo "  [FAIL] $2 does NOT contain: \"$3\""; FAIL=1; fi; }
check()  { chk "$HERE" "$1" "$2"; }
check34(){ chk "$R34" "$1" "$2"; }
check35(){ chk "$R35" "$1" "$2"; }
# Gate 3 (2026-10-10): Gate 0's repository quotations describe the pre-flip base,
# so they are read from that commit (R0538 FROZEN, 2f9bf3c6), not the working
# tree, which Gate 3 changes by design (ADR-0078). A missing commit fails closed.
BASE_COMMIT=2f9bf3c6
checkr() { N=$((N+1)); if git -C "$ROOT" show "$BASE_COMMIT:$1" 2>/dev/null | tr '\n\t' '  ' | tr -s ' ' | LC_ALL=C /bin/grep -a -q -F -- "$2"; then echo "  [PASS] $1: \"$2\""; else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi; }

echo "=== S5 DDI 0487 M.d (this release's excerpts) ==="
F=ddi0487_md_d1_4_6_4_async_masking_text.txt
check $F "An interrupt can be masked. A masked interrupt is not taken and remains pending."
check $F "If in AArch64 state and the target Exception level of an interrupt is lower than the current Exception level, the interrupt is masked."
check $F "If the target Exception level is EL1 and the interrupt does not have Superpriority or SCTLR_EL1.NMI is 0, the interrupt can be masked by the PSTATE.{A, I, F} bits."
F=ddi0487_md_d1_22_irq_fiq_masking.txt
check $F "When the interrupt is pending, it is taken regardless of the value of the PSTATE.{A, I, F, ALLINT} interrupt masks."
check $F "When the interrupt is pending, it might be subject to masking, as defined in RMHWBP or RGFXKY. If the interrupt is masked, it is not taken. If the interrupt is not masked, it is taken."
check $F "When the interrupt is pending, it is not taken, regardless of the value of the PSTATE.{A, I, F, ALLINT} interrupt masks."
check $F "Table D1-22 FIQ and IRQ interrupt exception targets and masking"
check $F "1 | x | 0 | 1 | 0 | x | 0 | B | B | C | C"
F=ddi0487_md_d1_24_serror_masking.txt
check $F "When the exception is pending, it is taken regardless of the value of the PSTATE.A mask."
check $F "The exception is not taken and remains pending, regardless of the PSTATE.A mask."
check $F "Table D1-24 SError exception masking when EL2 is using AArch64"
check $F "0b0 | 0b0 | 0b0 | 0b0 | X | 0b0 | 0b0 | 0b0 | 0b0 | B | B | C | C"

echo "=== earlier releases' excerpts (cited by path) ==="
check35 ddi0487_md_cptr_el2_tfp.txt "This control does not cause execution of any instructions to be trapped."
check35 ddi0487_md_cpacr_el1_fpen.txt "This control does not cause execution of any instructions to be trapped."
check35 ddi0487_md_cpacr_el1_msr.txt "if HaveEL(EL3) && CPTR_EL3().TCPAC == '1' then"
check35 ddi0487_md_cpacr_el1_msr.txt "if EL2Enabled() && CPTR_EL2().TCPAC == '1' then"
check35 ddi0487_md_d1_7_event_register_sev.txt "An event from a Generic Timer event stream, see Event streams."
check34 ddi0487_md_cptr_el3_tcpac.txt "EL2 accesses to the CPTR_EL2 or HCPTR, and EL2 and EL1 accesses to the CPACR_EL1 or CPACR, are trapped to EL3, unless they are trapped by CPTR_EL2.TCPAC."

echo "=== this repository's own lines the record relies on ==="
checkr src/hal/rpi4/boot.S "rather than relying on the firmware's own undocumented spin-table"
checkr src/hal/rpi4/boot.S "fact to establish, not assume, and a trap here would hang with no"
checkr src/hal/rpi4/boot.S "bic x0, x0, #(3 << 5)"
checkr src/hal/rpi4/boot.S "cmp x19, #2"
checkr src/hal/rpi4/boot.S "ldr x0, =0x30D00800"
checkr src/hal/rpi4/boot.S "mov x0, #0x3C5"
checkr src/hal/rpi4/smp_entry.S "boot lines and the first status lines are out first"
checkr src/hal/rpi4/smp_rpi4.c "smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1);"
checkr src/hal/rpi4/main.c "smp_rpi4_core0_vectors(); /* R0535 (ADR-0074 D6.5, Q2)"
checkr src/hal/rpi4/CMakeLists.txt 'option(AMINDS_SMP "R0535 (ADR-0074): release cores 1-3 into an idle loop'
checkr src/hal/rpi4/CMakeLists.txt 'message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused'
checkr src/hal/rpi4/CMakeLists.txt 'message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused'
checkr src/hal/rpi4/CMakeLists.txt 'message(STATUS "R0535 secondary release: ${AMINDS_SMP}'
checkr src/hal/rpi4/CMakeLists.txt "option(AMINDS_SMP_BARRIER "
checkr src/hal/rpi4/CMakeLists.txt "option(AMINDS_LINE_PROFILE "
checkr tools/board_compare.sh '/^\[BH\] / { flush_meta($0); next }'
checkr tools/board_compare.sh "sed -n 's/.* board-hash=on id=\\([^] ]*\\).*/\\1/p'"
checkr tools/check_rpi4_boot_image.sh "CPACR_EL1 is still never configured"
checkr tools/check_rpi4_boot_image.sh "fmov|fadd|fsub|fmul|fdiv|fcvt"
checkr tests/check_smp_release.sh 'for f in ("mmu.c", "mmu.h", "boot.S", "link.ld", "uart0.c", "uart0.h"):'
checkr tests/check_smp_release.sh 'bad.append("%s is not an option defaulting OFF" % o)'
checkr tests/check_smp_barrier.sh 'for f in ("boot.S", "mmu.c", "mmu.h", "link.ld", "uart0.c", "uart0.h", "config.txt", "smp_layout.h"'
checkr tests/check_smp_barrier.sh '("without AMINDS_SMP", ["-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=" + ROM]'
checkr tests/check_line_profile.sh '("without AMINDS_SMP", ["-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=" + ROM] + LPON'
checkr releases/R0534_Substrate_Probe/tests/target/01-probe.log "[SUBSTRATE] cptr_el2=0x000033FF"
checkr releases/R0534_Substrate_Probe/tests/target/01-probe.log "[SUBSTRATE] cpacr_el1=0x00000000"
checkr releases/R0535_Secondary_Release/tests/target/02-k-smp.log "cpacr_el1=0x00000000/0x00300000"
checkr releases/R0535_Secondary_Release/docs/gate4_board_sitting.md "The \`cyc/inst\` difference is −0.12 %, under the 2 % threshold."
checkr releases/R0535_Secondary_Release/docs/sources/verify_stub_fc0e73c_r0535.sh "#define SCR_VAL"
checkr releases/R0497_Bench_Image_Short_Path/specs/bench_image_short_path.md "riduci al minimo le evidenze di boot"
checkr docs/adr/0074-secondary-core-release.md "must carry the in-image on/off measurement (R0536's handshake"
checkr docs/adr/0074-secondary-core-release.md "No shipped image prints any of it"
checkr docs/adr/0077-smp-substrate-go-no-go.md "**R0539 = R-SMP-FLIP**"
checkr docs/adr/0077-smp-substrate-go-no-go.md "The GIC follows as R0540 only if Francesco wants R0510-B's timer before"
checkr PLATFORM_INPUT_MILESTONE_STATE.md "the ~6.3 % image-level variance stands"
checkr Aminds_Strategic_Roadmap_v2.1.md "every step passes the Reference build's host verification and a board benchmark before it ships"

echo "checks: $N"
if [ "$FAIL" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT"; else echo "QUOTATION CHECK FAILED"; fi
exit $FAIL
