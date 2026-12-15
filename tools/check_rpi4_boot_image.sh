#!/usr/bin/env bash
#
# check_rpi4_boot_image.sh
#
# Host-Side Automated Validation for R0123 (CPU Bare-Metal Bring-Up).
# There is no host-side test *executable* for this Release the way
# every other suite in this project has one: the build targets a
# freestanding AArch64 environment with no C library, so the usual
# CHECK()-based harness cannot run here at all, and QEMU's own Pi 4/
# BCM2711 machine support was not available/mature enough in this
# environment to serve as the "development aid" ADR-0002 allows. This
# script is the static safety net that fills the same role - see
# releases/R0123_CPU_Bare_Metal_Bring_Up/specs/validation_strategy.md.
#
# Usage: check_rpi4_boot_image.sh <path-to-elf> <path-to-kernel8.img>
#        check_rpi4_boot_image.sh --expect-simd neon|scalar <path-to-elf> <path-to-kernel8.img>   (R0583: the build's own expectation)

set -u
FAIL=0

# R0583 (ADR-0094 D4, RATIFIED by Francesco 2026-12-08; specs/neon_paths.md revision 4, NP-6.4): which FP/SIMD rule the image is judged by.
# The board build passes --expect-simd (neon when it assembled the kernels, scalar otherwise); every other caller passes nothing, and the
# image's OWN banner decides: an image whose AMINDS_IMAGE_CONFIG carries " simd=neon" is judged by the permit scan, any other by the rule
# every image before R0583 was judged by, unchanged. An argument that disagrees with the banner FAILS (an image that lost its token or its
# kernels, or a build that never got AM_SIMD_NEON, can never pass under the other rule).
SIMD_ARG=""
if [ "${1:-}" = "--expect-simd" ]; then
    SIMD_ARG="${2:-}"
    case "${SIMD_ARG}" in
        neon|scalar) shift 2 ;;
        *) echo "usage: check_rpi4_boot_image.sh [--expect-simd neon|scalar] <elf> <kernel8.img>"; exit 2 ;;
    esac
fi

ELF="${1:?usage: check_rpi4_boot_image.sh <elf> <kernel8.img>}"
IMG="${2:?usage: check_rpi4_boot_image.sh <elf> <kernel8.img>}"
OBJDUMP="${RPI4_OBJDUMP:-aarch64-none-elf-objdump}"
NM="${RPI4_NM:-${OBJDUMP%objdump}nm}"
READELF="${RPI4_READELF:-aarch64-none-elf-readelf}"

# ------------------------------------------------------------------
# R0468 (specs/boot_image_check_tool_guard.md §3). THE TOOLS ARE CHECKED
# ONCE, HERE, BEFORE ANY VERDICT IS PRINTED.
#
# Without this the script cannot tell a missing tool from a broken image:
# empty readelf/nm/objdump output made four clauses report image defects
# and ELEVEN clauses PASS VACUOUSLY - including "no undefined symbols at
# all", which the libc loop below delegates its whole guarantee to, so a
# genuinely unresolved memset read as "inlined away under LTO"
# (releases/R0468_Boot_Image_Check_Tool_Guard/docs/research_gate0.md §1).
#
# It refuses rather than skips, which is what four other scripts here do
# (check_r0463_line_spelling.sh, check_storage_confinement.sh,
# check_fatfs_call_sites.sh, check_fatfs_vendoring.sh): the clause a skip
# would hide is the floating-point one. In an AMINDS_SMP=OFF image it guards
# against a trap on real hardware (core 0's CPACR_EL1 is never configured
# there); in an AMINDS_SMP image boot.S opens FP/SIMD on core 0 (R0539,
# ADR-0078 D3), nothing traps, and this clause is the only guard.
#
# It cannot break a build: the cross `verify` passes all three tools
# explicitly from RPI4_TOOLCHAIN_BIN (src/hal/rpi4/CMakeLists.txt) and
# cannot be configured without the toolchain, so there the guard never
# fires. The SOURCE-LEVEL clauses need no toolchain and still run.
# ------------------------------------------------------------------
HAVE_OBJDUMP=1; HAVE_NM=1; HAVE_READELF=1
for t in OBJDUMP NM READELF; do
    eval "bin=\${${t}}"
    if ! command -v "${bin}" >/dev/null 2>&1; then
        echo "  [FAIL] required tool '${bin}' not found - set RPI4_${t} to the cross ${t} (the cross verify sets it from RPI4_TOOLCHAIN_BIN)"
        eval "HAVE_${t}=0"
        FAIL=1
    fi
done
# R0468 Gate 3, found by acceptance criterion A6 and repaired before the
# release shipped: this block used to print the WHOLE list of eight groups
# whatever was missing, so a run lacking only READELF denied performing the
# five NM clauses it had just performed and printed passes for. A check that
# says something it has not established is the defect this release removes;
# saying it in the other direction is the same defect wearing a hat. The list
# is therefore built from the tools actually absent.
WITHHELD=""
[ "${HAVE_READELF}" = 0 ] && WITHHELD="${WITHHELD}
    - the ELF entry point (READELF)"
[ "${HAVE_OBJDUMP}" = 0 ] && WITHHELD="${WITHHELD}
    - the floating-point/SIMD scan, and the libc self-call loop (OBJDUMP)"
[ "${HAVE_NM}" = 0 ] && WITHHELD="${WITHHELD}
    - .bss size and alignment, _stack_top, the undefined-symbol check, the
      libc resolution loop, and the storage entry points (NM)"
if [ -n "${WITHHELD}" ]; then
    echo "  NOT PERFORMED, for want of the tool named beside each:${WITHHELD}"
    echo "  This run has NOT validated the image. The source-level clauses need"
    echo "  no toolchain and do run below."
fi
if [ "${HAVE_READELF}" = 1 ]; then
echo "=== Checking ${ELF} entry point ==="
ENTRY=$("${READELF}" -h "${ELF}" 2>/dev/null | awk '/Entry point address/ {print $NF}')
if [ "${ENTRY}" = "0x80000" ]; then
    echo "  [PASS] ELF entry point is 0x80000 (Pi 4 kernel8.img load address)"
else
    echo "  [FAIL] ELF entry point is '${ENTRY}', expected 0x80000"
    FAIL=1
fi
fi

if [ "${HAVE_OBJDUMP}" = 1 ]; then
echo "=== Checking for floating-point/SIMD instructions ==="
# R0463 Gate 3 part 3 - A DEFECT IN THIS CHECK, found by the image growing.
#
# The pattern used to run over the WHOLE objdump line, ADDRESS COLUMN
# INCLUDED, and an AArch64 address is hexadecimal. The moment the image grew
# past 0xfadd0 - linking R0463's storage path did it - the addresses "fadd0",
# "fadd4", "fadd8" and "faddc" matched the mnemonic `fadd`, and this check
# FAILED on four ordinary `ldr w0, [x7, #72]` instructions. Any release that
# pushed .text past that address would have hit it; R0463 was first.
#
# The guarantee is unchanged - no FP/SIMD instruction may be in the image while
# -mgeneral-regs-only stays; in AMINDS_SMP images core 0 (boot.S, R0539,
# ADR-0078 D3) and cores 1-3 (smp_entry.S, ADR-0074 D5) enable FP/SIMD, the
# premise "CPACR_EL1 is never configured" is false there, and the image still
# contains none. Only the column read changes: objdump -d
# separates "addr:", the encoding, the mnemonic and the operands with TABs, so
# fields 3 and 4 are the instruction and nothing else. The offending lines are
# printed now too, so the next failure is diagnosable instead of a bare verdict.
# R0539 (ADR-0078 D3.5): the rule is over OPERANDS (any v/q/d/s/h/b register token), no longer a list of mnemonics, and lives in
# tools/rpi4_fpsimd_filter.sh so that its tests can feed it mutants (releases/R0539_SMP_Flip/tests/host/).
# R0539 Gate 2 C3 (specs/smp_flip.md 2.7): the scan may not pass vacuously. A missing, unreadable or renamed filter used to leave
# FPSIMD empty and print the PASS below, which is R0468's defect class again (a guard that passes because its tool is absent).
# So: the filter file must be readable, and three embedded controls in objdump's TAB-separated form are run through it BEFORE the
# image is read - a mnemonic control (fadd), an operand-only control (eor v16.16b: R0468's list does not name it, only the
# register rule catches it) and a clean control (mrs x0, fpcr: must print nothing). A miss is "the scan is broken", not a statement
# about the image. The filter's exit status is not trusted (it is 0 by design); its output is.
FILTER="$(dirname "${BASH_SOURCE[0]}")/rpi4_fpsimd_filter.sh"
SCAN_OK=1
if ! { [ -f "${FILTER}" ] && [ -r "${FILTER}" ]; }; then
    echo "  [FAIL] the FP/SIMD scan is broken (filter '${FILTER}' missing or unreadable)"
    SCAN_OK=0; FAIL=1
else
    CTL_MN=$(printf '   80000:\t1e222820 \tfadd\ts0, s1, s2\n' | bash "${FILTER}" 2>/dev/null)
    CTL_OP=$(printf '   80004:\t6e311e10 \teor\tv16.16b, v16.16b, v17.16b\n' | bash "${FILTER}" 2>/dev/null)
    CTL_CL=$(printf '   80008:\td53b4400 \tmrs\tx0, fpcr\n' | bash "${FILTER}" 2>/dev/null)
    case "${CTL_MN}" in *fadd*) ;; *) echo "  [FAIL] the FP/SIMD scan is broken (control mnemonic)"; SCAN_OK=0; FAIL=1 ;; esac
    case "${CTL_OP}" in *v16*) ;; *) echo "  [FAIL] the FP/SIMD scan is broken (control operand)"; SCAN_OK=0; FAIL=1 ;; esac
    if [ -n "${CTL_CL}" ]; then echo "  [FAIL] the FP/SIMD scan is broken (control clean)"; SCAN_OK=0; FAIL=1; fi
    if [ "${SCAN_OK}" = 1 ]; then
        echo "  [PASS] FP/SIMD scan controls hold (mnemonic, operand-only, clean)"
    fi
fi
# R0583 (ADR-0094 D4, RATIFIED by Francesco 2026-12-08, his Q3 a; specs/neon_paths.md revision 4, NP-6.1, NP-6.4, NP-6.5) - THE PERMIT SCAN.
# An image that carries the two NEON kernels (its banner says " simd=neon") holds FP/SIMD operands by design, inside exactly two symbols. The
# rule above would fail it; it is judged instead by an ALLOW-LIST BY ADDRESS (tools/rpi4_fpsimd_permitted.txt): every FP/SIMD line must lie
# inside a permitted kernel's [st_value, st_value + st_size) AND be on that kernel's list (mnemonic and operand shape, each row with its DDI
# 0487 page), and the kernels must be LEAVES (no bl/blr inside them: the leaf pass, which the filter cannot do - a call has no FP/SIMD
# operand). The scalar rule below stays byte for byte as it was (R0539's and R0543's mutants edit its text), beside this branch.
# Ten embedded controls in objdump's TAB-separated form, through a synthetic permit file and a synthetic `nm -S` file, run BEFORE the image
# is read; a miss is "the permit scan is broken", not a statement about the image (R0468, ADR-0078 D3.5's C3).
SIMD_TOKEN=scalar
if grep -qa -F -- ' simd=neon' "${IMG}" 2>/dev/null; then
    SIMD_TOKEN=neon
fi
SIMD_EXPECT="${SIMD_ARG:-${SIMD_TOKEN}}"
if [ "${SIMD_EXPECT}" != "${SIMD_TOKEN}" ]; then
    echo "  [FAIL] the build expects '${SIMD_EXPECT}' (--expect-simd) but the image's banner says '${SIMD_TOKEN}' (the token ' simd=neon' is the image's own witness, R0583)"
    FAIL=1
fi
echo "  SIMD rule: ${SIMD_EXPECT} (banner: ${SIMD_TOKEN}${SIMD_ARG:+; --expect-simd ${SIMD_ARG}})"
if [ "${SIMD_EXPECT}" = neon ]; then
PERMIT="$(dirname "${BASH_SOURCE[0]}")/rpi4_fpsimd_permitted.txt"
PHELPER="$(dirname "${BASH_SOURCE[0]}")/rpi4_fpsimd_permit.py"
PSCAN_OK="${SCAN_OK}"
PTMP=$(mktemp -d "${TMPDIR:-/tmp}/r0583-permit.XXXXXX")
if ! { [ -f "${PERMIT}" ] && [ -r "${PERMIT}" ] && [ -f "${PHELPER}" ] && [ -r "${PHELPER}" ]; }; then
    echo "  [FAIL] the permit scan is broken (permit list '${PERMIT}' or helper '${PHELPER}' missing or unreadable)"
    PSCAN_OK=0; FAIL=1
fi
if [ "${PSCAN_OK}" = 1 ]; then
    printf 'symbol am_den_spr_step_neon\nadd\tv.8b,v.8b,v.8b\tC7.2.2\tC7-2943..C7-2944\tADD (vector)\n' > "${PTMP}/permit"
    printf '%s\n' '0000000000090000 0000000000000040 T am_den_spr_step_neon' '0000000000090100 0000000000000040 t am_denise_replay' \
        '0000000000090300 0000000000000040 T am_den_spr_step_neon_x' '0000000000090400 0000000000000040 T xam_den_spr_step_neon' \
        '0000000000090500 0000000000000040 t am_den_spr_step_neon.constprop.0' '0000000000090600 0000000000000040 t am_den_spr_step_neon.lto_priv.0' \
        '0000000000090700 0000000000000040 t am_den_spr_step_neon.isra.0' '0000000000090800 0000000000000040 t am_den_spr_step_neon.part.0' \
        '0000000000090900 0000000000000040 t am_den_spr_step_neon.cold' > "${PTMP}/nm"
    printf '%s\n' '0000000000090100 0000000000000040 t am_denise_replay' > "${PTMP}/nm_absent"
    : > "${PTMP}/nm_empty"
    pctl() {   # pctl <address> <encoding> <mnemonic> <operands> [nm-file] [permit-file]
        printf '   %s:\t%s \t%s\t%s\n' "$1" "$2" "$3" "$4" | bash "${FILTER}" --permit "${6:-${PTMP}/permit}" --symbols "${5:-${PTMP}/nm}" 2>/dev/null
    }
    pbad() { echo "  [FAIL] the permit scan is broken (control $1)"; PSCAN_OK=0; FAIL=1; }
    [ -z "$(pctl 90000 0e348484 add 'v4.8b, v4.8b, v20.8b')" ] || pbad "(4): a listed instruction inside a permitted kernel was printed"
    [ -n "$(pctl 90100 0e348484 add 'v4.8b, v4.8b, v20.8b')" ] || pbad "(5): an FP/SIMD line inside a non-permitted symbol passed"
    [ -n "$(pctl 90040 0e348484 add 'v4.8b, v4.8b, v20.8b')" ] || pbad "(6): an FP/SIMD line one byte past a permitted kernel passed"
    [ -n "$(pctl 90004 0e203820 suqadd 'v0.8b, v1.8b')" ] || pbad "(7): suqadd inside a permitted kernel passed"
    [ -n "$(pctl 90008 1e232841 fadd 's1, s2, s3')" ] || pbad "(8): fadd inside a permitted kernel passed"
    [ -n "$(pctl 90300 0e348484 add 'v4.8b, v4.8b, v20.8b')" ] || pbad "(9): the look-alike am_den_spr_step_neon_x passed"
    [ -n "$(pctl 90400 0e348484 add 'v4.8b, v4.8b, v20.8b')" ] || pbad "(9): the look-alike xam_den_spr_step_neon passed"
    for a in 90500 90600 90700 90800 90900; do
        [ -z "$(pctl "${a}" 0e348484 add 'v4.8b, v4.8b, v20.8b')" ] || pbad "(9): a clone suffix of the permitted name at ${a} was printed"
    done
    LEAF_IN=$(printf '   90010:\t94000040 \tbl\t90110 <am_denise_replay>\n' | python3 -I "${PHELPER}" --leaf --permit "${PTMP}/permit" --symbols "${PTMP}/nm" 2>/dev/null)
    LEAF_OUT=$(printf '   90110:\t97ffffc0 \tbl\t90010 <am_den_spr_step_neon+0x10>\n' | python3 -I "${PHELPER}" --leaf --permit "${PTMP}/permit" --symbols "${PTMP}/nm" 2>/dev/null)
    [ -n "${LEAF_IN}" ] || pbad "(10): a bl inside a permitted kernel was not printed by the leaf pass"
    [ -z "${LEAF_OUT}" ] || pbad "(10): a bl outside every permitted kernel was printed by the leaf pass"
    [ -n "$(pctl 9000c 4e348484 add 'v4.16b, v4.16b, v20.16b')" ] || pbad "(11): a listed mnemonic in an unlisted shape passed"
    [ -n "$(pctl 90000 0e348484 add 'v4.8b, v4.8b, v20.8b' "${PTMP}/nm" "${PTMP}/absent")" ] || pbad "(12): a missing permit list passed"
    [ -n "$(pctl 90000 0e348484 add 'v4.8b, v4.8b, v20.8b' "${PTMP}/nm_empty")" ] || pbad "(13): an empty symbol file passed"
    [ -n "$(pctl 90100 0e348484 add 'v4.8b, v4.8b, v20.8b' "${PTMP}/nm_absent")" ] || pbad "(13): a listed kernel absent from the symbols passed"
    if [ "${PSCAN_OK}" = 1 ]; then
        echo "  [PASS] permit scan controls hold (4) inside, (5) other symbol, (6) past the end, (7) suqadd, (8) fadd, (9) look-alikes and clone suffixes, (10) the leaf pass both ways, (11) an unlisted shape, (12) no list, (13) no symbols / an absent kernel"
    fi
fi
if [ "${PSCAN_OK}" = 1 ]; then
    "${NM}" -S --defined-only "${ELF}" > "${PTMP}/elf.nm" 2>/dev/null
    PALL=$("${OBJDUMP}" -d "${ELF}" 2>/dev/null | bash "${FILTER}" | grep -c .)
    PFPSIMD=$("${OBJDUMP}" -d "${ELF}" 2>/dev/null | bash "${FILTER}" --permit "${PERMIT}" --symbols "${PTMP}/elf.nm")
    PLEAF=$("${OBJDUMP}" -d "${ELF}" 2>/dev/null | python3 -I "${PHELPER}" --leaf --permit "${PERMIT}" --symbols "${PTMP}/elf.nm")
    if [ -n "${PFPSIMD}${PLEAF}" ]; then
        echo "  [FAIL] FP/SIMD outside the permitted kernels, or not on their allow-list, or a call inside a kernel (R0583's permit scan):"
        printf '%s\n' "${PFPSIMD}" "${PLEAF}" | grep . | head -10 | sed 's/^/      /'
        FAIL=1
    elif [ "${PALL}" -eq 0 ]; then
        echo "  [FAIL] the image's banner says ' simd=neon' but its disassembly holds no FP/SIMD instruction (the kernels are not in the image)"
        FAIL=1
    else
        echo "  [PASS] FP/SIMD only inside the permitted kernels, each instruction on its allow-list, the kernels leaves (${PALL} FP/SIMD instructions; R0583's permit scan)"
    fi
fi
rm -f "${PTMP}/permit" "${PTMP}/nm" "${PTMP}/nm_absent" "${PTMP}/nm_empty" "${PTMP}/elf.nm"
rmdir "${PTMP}" 2>/dev/null
fi
if [ "${SIMD_EXPECT}" = scalar ]; then
if [ "${HAVE_NM}" = 1 ] && "${NM}" --defined-only "${ELF}" 2>/dev/null | grep -qE '[[:space:]]am_(den_spr_step|pa_tap)_neon([.]|$)'; then
    echo "  [FAIL] the image holds a NEON kernel symbol but is judged as scalar (its banner lacks ' simd=neon', or --expect-simd scalar on a NEON build)"
    FAIL=1
fi
if [ "${SCAN_OK}" = 1 ]; then
FPSIMD=$("${OBJDUMP}" -d "${ELF}" 2>/dev/null | bash "${FILTER}")
if [ -n "${FPSIMD}" ]; then
    echo "  [FAIL] floating-point/SIMD instruction found in disassembly - no FP/SIMD instruction may be in the image while -mgeneral-regs-only stays (AMINDS_SMP images open FP/SIMD on every core and nothing traps; AMINDS_SMP=OFF images never configure CPACR_EL1), so any such instruction is a defect:"
    printf '%s\n' "${FPSIMD}" | head -10 | sed 's/^/      /'
    FAIL=1
else
    echo "  [PASS] no floating-point/SIMD instruction or register operand in disassembly (instruction columns)"
fi
fi
fi
fi

echo "=== Checking kernel8.img size ==="
SIZE=$(wc -c < "${IMG}" 2>/dev/null || echo 0)
# R0573: the bound is 2 MiB, not 1 MiB (dated 2026-11-28): the usb-kbd image (the keyboard glue, the six units, core 0's tables) is 1,059,228 bytes, 10,652 over 1 MiB, the USB-host-only image
# 1,040,332 (the margin was 8,244 bytes). The check's purpose is unchanged - an empty image or a .bss that was not NOLOAD (the image would be about 12 MB) - and 2 MiB still catches both.
if [ "${SIZE}" -gt 0 ] && [ "${SIZE}" -lt 2097152 ]; then
    echo "  [PASS] kernel8.img is ${SIZE} bytes (sane range for this Release's own minimal scope)"
else
    echo "  [FAIL] kernel8.img is ${SIZE} bytes - either empty or implausibly large (check that .bss is marked NOLOAD in link.ld)"
    FAIL=1
fi

# ------------------------------------------------------------------
# R0374 additions. R0123's image was three translation units and an
# empty .bss; this one links 55,096 lines of machine model and 1.39 MiB
# of .bss. These three checks exist because nobody had looked.
# ------------------------------------------------------------------

sym_addr() { "${NM}" "${ELF}" 2>/dev/null | awk -v s="$1" '$3 == s { print $1 }' | head -1; }

if [ "${HAVE_NM}" = 1 ]; then
echo "=== Checking .bss size (R0374) ==="
BSS_START=$(sym_addr __bss_start)
BSS_END=$(sym_addr __bss_end)
if [ -z "${BSS_START}" ] || [ -z "${BSS_END}" ]; then
    echo "  [FAIL] __bss_start / __bss_end not found in the ELF"
    FAIL=1
else
    BSS_SIZE=$(( 0x${BSS_END} - 0x${BSS_START} ))
    echo "  __bss_start=0x${BSS_START}  __bss_end=0x${BSS_END}  size=${BSS_SIZE} bytes"
    # am_machine_t is 1,311,416 bytes and ADR-0018's dispatch index is a
    # further 131,072. Anything far outside that is a linking surprise,
    # which is the whole point of printing it.
    # R0543 (ADR-0082 D11 and SPEC 4, RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q1 (xi)): the shipped image is the cores image (image C) since the flip, and its machine is 5,060,736 bytes, not
    # 1,486,032 (main.c's two _Static_asserts, ADR-0081 D6.5): its .bss is 9,075,160 bytes and the fixed upper bound 8,388,608 (8 MiB,
    # a sanity bound set when the machine was 1.4 MiB) fails on it. The bound is therefore stated against the machine the image
    # contains: g_machine's own size is read from the ELF (nm -S) and the upper bound is 8,388,608 plus the machine's growth over the
    # OFF machine, 1,486,032 (= 8,388,608 exactly for every non-cores image: nothing else moves); the lower bound is the larger of the
    # [R0559 / ADR-0041 Amendment A1 D8 T6, RATIFIED 2026-11-15: the OFF machine is 1,486,048 since R0559 (the deferred audio countdown's two
    # fields, the measured figure), and the constant below moves with it, so that the bound is still 8,388,608 exactly for a non-cores image;
    # the cores machine did not move.]
    # [R0563 / ADR-0023 Amendment A2, RATIFIED 2026-11-18: the OFF machine is 1,486,096 since R0563 (the register-write window and the sample
    # point, +48, the measured figure), and the constant below moves with it; the cores machine did not move.]
    # [R0563 / ADR-0023 Amendment A3, RATIFIED 2026-11-21: the OFF machine is 1,486,080 since A3 (ipl_clock becomes the pointer ipl_clock_src,
    # ipl_poll_cck goes, -16, the measured figure), and the constant below moves with it; the cores machine did not move.]
    # [R0565 / ADR-0011 A1 and ADR-0087, RATIFIED 2026-11-22: the OFF machine is 1,486,096 since R0565 (am_cpu_t's cur_opcode and
    # trace_pending, +16 with alignment, the measured figure), and the constant below moves with it; the cores machine did not move.]
    # [R0586 / ADR-0035 A1, RATIFIED 2026-12-12: the OFF machine is 1,486,112 since R0586 (am_cpu_t's pq_pc, pq_w[2] and pq_valid, +16 with
    # alignment, the measured figure), and the constant below moves with it; the cores and XD machines did not move.]
    # old 1,400,000 and g_machine's size (g_machine is in .bss, so a .bss smaller than it is a linking surprise).
    GM_SIZE=$("${NM}" -S "${ELF}" 2>/dev/null | awk '$4 ~ /^g_machine(\.|$)/ { print $2; exit }')
    if [ -z "${GM_SIZE}" ]; then
        echo "  [FAIL] g_machine (or its LTO-renamed g_machine.*) not found with a size in the ELF - the .bss bound cannot be derived"
        FAIL=1
    else
        GM_SIZE=$(( 0x${GM_SIZE} ))
        BSS_MIN=1400000; [ "${GM_SIZE}" -gt "${BSS_MIN}" ] && BSS_MIN="${GM_SIZE}"
        # [R0571, ADR-0092 D9.1, RATIFIED by Francesco 2026-11-24; spec 9.1] AN IMAGE BUILT WITH AMINDS_EXT_DRIVES carries DF1-DF3's media and
        # disk I/O instances (g_xd_medium, g_xd_io, about 8.15 MB) and three more storage load records: the bound is stated against what the
        # image contains, as R0543 stated it against g_machine. XD_SIZE = the nm -S sizes of g_xd_medium and g_xd_io (or their LTO-renamed
        # g_xd_medium.* / g_xd_io.*) plus XD_REC, three records of 14,104 bytes (struct am_storage_rec, asserted in am_storage_rpi4.c); 0 for an
        # image with neither symbol, so a default image's bound, and every line this script prints for it, are today's.
        XD_REC=$(( 3 * 14104 ))
        XD_SIZE=0
        for XH in $("${NM}" -S "${ELF}" 2>/dev/null | awk '$4 ~ /^(g_xd_medium|g_xd_io)(\.|$)/ { print $2 }'); do XD_SIZE=$(( XD_SIZE + 0x${XH} )); done
        [ "${XD_SIZE}" -gt 0 ] && XD_SIZE=$(( XD_SIZE + XD_REC ))
        # [R0592, ADR-0097 D2, RATIFIED by Francesco 2026-12-15; spec KS-6.1, AT-14] A KICKSTART IMAGE carries the card's ROM buffer, g_ks_rom_buf (262,144 bytes, main.c), in .bss: the
        # bound is stated against what the image contains, as R0543 stated it against g_machine and R0571 against the external drives. KS_SIZE = the nm -S size of g_ks_rom_buf (or its
        # LTO-renamed g_ks_rom_buf.*); 0 for an image without the symbol, so every other image's bound, and every line this script prints for it, are today's. The H image (the board hash,
        # flip off) had 195,000 bytes of slack under the old bound and the buffer is larger; the check's purpose (a missing machine, a .bss that is not NOLOAD) is unchanged.
        KS_SIZE=0
        for KH in $("${NM}" -S "${ELF}" 2>/dev/null | awk '$4 ~ /^g_ks_rom_buf(\.|$)/ { print $2 }'); do KS_SIZE=$(( KS_SIZE + 0x${KH} )); done
        BSS_MAX=$(( 8388608 + GM_SIZE - 1486112 + XD_SIZE ))
        BSS_MAX=$(( BSS_MAX + KS_SIZE ))   # R0592: a separate line, so the pinned text of the line above (check_cores_default.sh CD4 and the mutants that anchor on it) is untouched
        if [ "${BSS_SIZE}" -ge "${BSS_MIN}" ] && [ "${BSS_SIZE}" -lt "${BSS_MAX}" ]; then
            echo "  [PASS] .bss is ${BSS_SIZE} bytes (g_machine ${GM_SIZE}; bound [${BSS_MIN}, ${BSS_MAX}) ) - the machine instance and the dispatch index are linked"
            [ "${XD_SIZE}" -gt 0 ] && echo "  [PASS] [R0571] the bound includes the external drives' statics and records, ${XD_SIZE} bytes (ADR-0092 D9.1)"
            [ "${KS_SIZE}" -gt 0 ] && echo "  [PASS] [R0592] the bound includes the card's ROM buffer, ${KS_SIZE} bytes (ADR-0097 D2)"
        else
            echo "  [FAIL] .bss is ${BSS_SIZE} bytes - expected [${BSS_MIN}, ${BSS_MAX}) for a g_machine of ${GM_SIZE} bytes; is g_machine actually linked?"
            FAIL=1
        fi
    fi
    # boot.S clears .bss eight bytes at a time and stops on x0 >= x1.
    if [ $(( 0x${BSS_END} % 8 )) -eq 0 ] && [ $(( 0x${BSS_START} % 8 )) -eq 0 ]; then
        echo "  [PASS] both __bss_start and __bss_end are 8-byte aligned - bss_clear_loop can neither overrun nor under-clear"
    else
        echo "  [FAIL] .bss bounds are not 8-byte aligned - bss_clear_loop would overrun or under-clear"
        FAIL=1
    fi
fi
fi

if [ "${HAVE_NM}" = 1 ]; then
echo "=== Checking _stack_top (R0374) ==="
STACK_TOP=$(sym_addr _stack_top)
if [ -z "${STACK_TOP}" ]; then
    echo "  [FAIL] _stack_top not found in the ELF"
    FAIL=1
else
    echo "  _stack_top=0x${STACK_TOP}"
    # It must sit above .bss (the stack is placed after it) and well
    # inside the Pi 4's RAM. The concern is not capacity; it is that
    # nobody has looked.
    if [ -n "${BSS_END}" ] && [ $(( 0x${STACK_TOP} )) -gt $(( 0x${BSS_END} )) ] \
       && [ $(( 0x${STACK_TOP} )) -lt $(( 0x10000000 )) ]; then
        echo "  [PASS] _stack_top is above __bss_end and inside RAM"
    else
        echo "  [FAIL] _stack_top=0x${STACK_TOP} does not sit above __bss_end inside RAM"
        FAIL=1
    fi
fi
fi

if [ "${HAVE_NM}" = 1 ]; then
echo "=== Checking freestanding libc resolution (R0374) ==="
UNDEF=$("${NM}" -u "${ELF}" 2>/dev/null | grep -v '^\s*$' | wc -l)
if [ "${UNDEF}" -eq 0 ]; then
    echo "  [PASS] the linked image has no undefined symbols at all"
else
    echo "  [FAIL] ${UNDEF} undefined symbol(s) remain in the linked image:"
    "${NM}" -u "${ELF}" 2>/dev/null | sed 's/^/      /'
    FAIL=1
fi
fi
# R0435 (RTF-2): under -flto the compiler inlines memset/memcpy/snprintf
# into their callers, so they lose their standalone symbols and `nm`
# finds no `T ${f}`. The guarantee this loop exists for - a -nostdlib
# link must not leave any of them UNRESOLVED - is already given by the
# "no undefined symbols at all" check above, which runs first and fails
# on a genuinely missing memset. So a symbol that is neither a local
# T/t definition NOR undefined has been inlined away, and that is a
# PASS, not a FAIL; a real unresolved reference still fails the
# no-undefined check. This restores 14/14 under LTO without weakening
# the guarantee (D3).
# R0463 (ADR-0060 S2 point 1): memcmp and strchr join the set, for FatFs.
# Until a caller is linked they are unreferenced and LTO drops them, so the
# "inlined away" branch passes for them; tests/check_fatfs_vendoring.sh
# disassembles a non-LTO object of freestanding.c in the host `verify` as well.
# R0532 (ADR-0072 A1.D4, specification 2.4 (1a); the blind Gate 2's C2): under -flto the out-of-line copy of a function can be a
# CLONE - `memcpy.isra.0`, `memset.constprop.0`, `x.part.0` - and the patterns below matched only the bare name, so for a clone every
# pass was vacuous. FAM is the family: the bare name or the name with one or more `.suffix` parts, i.e. ${f}(\.[A-Za-z0-9_.]+)?
# (the dot is spelled [.] where awk reads the pattern). "Inlined away" is reported only when no symbol of the family exists.
if [ "${HAVE_NM}" = 1 ]; then
for f in memset memcpy snprintf memcmp strchr; do
    if "${NM}" "${ELF}" 2>/dev/null | grep -qE "^[0-9a-f]+ [Tt] ${f}(\.[A-Za-z0-9_.]+)?\$"; then
        echo "  [PASS] ${f} resolves to a local definition in src/hal/rpi4"
    elif "${NM}" -u "${ELF}" 2>/dev/null | grep -qE "[[:space:]]${f}(\.[A-Za-z0-9_.]+)?\$"; then
        echo "  [FAIL] ${f} is UNDEFINED - a -nostdlib link cannot supply it"
        FAIL=1
    else
        echo "  [PASS] ${f} inlined away under LTO (no undefined reference remains)"
    fi
done
fi
# memset, memcpy, memcmp and strchr must not have been compiled into calls to
# themselves.
if [ "${HAVE_OBJDUMP}" = 1 ]; then
for f in memset memcpy memcmp strchr; do
    # the body of the function AND of every clone of its family (R0532 C2): no `bl` to any symbol of the family
    if "${OBJDUMP}" -d "${ELF}" 2>/dev/null \
       | awk "/^[0-9a-f]+ <${f}([.][A-Za-z0-9_.]+)?>:/,/^\$/" | grep -qE "bl[[:space:]]+.*<${f}([.][A-Za-z0-9_.]+)?>"; then
        echo "  [FAIL] ${f} contains a call to ${f} - the loop was pattern-matched back into a libc call"
        FAIL=1
    else
        echo "  [PASS] ${f} does not call itself"
    fi
done
fi

# ------------------------------------------------------------------
# R0375. The guest binary is embedded byte-for-byte, not rebuilt: a
# guest recompiled for the occasion tests a different program. This
# asserts the embedded image against the frozen artefact's own hash.
# ------------------------------------------------------------------
echo "=== Checking the audio drain never prints (R0453) ==="
# The drain runs as the UART's TX-wait hook (uart0_set_wait_hook): a print
# inside the audio driver would recurse through that wait. Comments are
# stripped first so prose mentioning uart0_ does not count.
AUD="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/am_audio_rpi4.c"
NPRINT=$(sed -e 's://.*$::' "${AUD}" | perl -0777 -pe 's{/\*.*?\*/}{}gs' | grep -c 'uart0_' || true)
if [ "${NPRINT}" -eq 0 ]; then
    echo "  [PASS] am_audio_rpi4.c makes no uart0_ call (the drain may run inside the UART wait)"
else
    echo "  [FAIL] am_audio_rpi4.c makes ${NPRINT} uart0_ reference(s) - the drain would recurse through the UART wait hook"
    FAIL=1
fi

# R0454 (ADR-0056 D1, D8 "Boot-image check clauses"): the DMA path's
# producer runs in the same hooks - the UART's TX wait AND the framebuffer
# driver's mailbox wait - so neither file on that path may print (uart0_)
# or make a mailbox call (the framebuffer driver's am_fb_rpi4_* entry points,
# or any mbox/MBOX machinery of its own). The mask is queried by main.c and
# passed in. Comments are stripped first, as above.
echo "=== Checking the DMA audio path never prints and never calls the mailbox (R0454) ==="
for SRCF in am_audio_rpi4.c am_pwm_dma_rpi4.c am_audio_rs_window.c; do
    P="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/${SRCF}"
    if [ ! -f "${P}" ]; then
        echo "  [FAIL] ${SRCF} not found"
        FAIL=1
        continue
    fi
    CODE=$(sed -e 's://.*$::' "${P}" | perl -0777 -pe 's{/\*.*?\*/}{}gs')
    NU=$(printf '%s\n' "${CODE}" | grep -c 'uart0_' || true)
    NM_=$(printf '%s\n' "${CODE}" | grep -ciE 'am_fb_rpi4_|mbox' || true)
    if [ "${NU}" -eq 0 ]; then
        echo "  [PASS] ${SRCF} makes no uart0_ call"
    else
        echo "  [FAIL] ${SRCF} makes ${NU} uart0_ reference(s) - the producer would recurse through the UART wait hook"
        FAIL=1
    fi
    if [ "${NM_}" -eq 0 ]; then
        echo "  [PASS] ${SRCF} makes no mailbox call (no am_fb_rpi4_*, no mbox)"
    else
        echo "  [FAIL] ${SRCF} makes ${NM_} mailbox reference(s) - the producer would recurse through the mailbox wait hook"
        FAIL=1
    fi
    # R0463 (ADR-0059 D3 item 2, "Enforcement"): the audio path runs as the
    # storage driver's wait hook too, so it makes no storage call - no block
    # device, no storage file, no SHA-256, no FatFs call or disk_* seam.
    NS=$(printf '%s\n' "${CODE}" | grep -cE 'am_sd_rpi4_|am_storage_|am_sha256_|disk_(initialize|status|read|write|ioctl)|\bf_(mount|open|close|read|write|lseek|sync|opendir|readdir|closedir)[[:space:]]*\(' || true)
    if [ "${NS}" -eq 0 ]; then
        echo "  [PASS] ${SRCF} makes no storage call (no am_sd_rpi4_*, am_storage_*, am_sha256_*, FatFs or disk_*)"
    else
        echo "  [FAIL] ${SRCF} makes ${NS} storage reference(s) - the producer runs inside the storage driver's wait hook (ADR-0059 D3)"
        FAIL=1
    fi
done

# R0463 (specs/sd_storage_path.md §1.1; ADR-0059 D3): the EMMC2 block device
# runs inside a wait hook's caller chain, so it never prints and never calls
# the mailbox (the stage reads the mailbox base clock and hands it in).
echo "=== Checking the EMMC2 block device never prints and never calls the mailbox (R0463) ==="
SDF="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/am_sd_rpi4.c"
if [ ! -f "${SDF}" ]; then
    echo "  [FAIL] am_sd_rpi4.c not found"
    FAIL=1
else
    SDCODE=$(sed -e 's://.*$::' "${SDF}" | perl -0777 -pe 's{/\*.*?\*/}{}gs')
    NU=$(printf '%s\n' "${SDCODE}" | grep -cE 'uart0_|printf|puts' || true)
    # The mailbox's call machinery, case-sensitive: the driver legitimately
    # holds a field named mbox_base_clock_hz, which the stage fills (R0463
    # Gate 3: a case-insensitive "mbox" matched that field name four times).
    NM_=$(printf '%s\n' "${SDCODE}" | grep -cE 'am_fb_rpi4_|mbox_call|g_mbox|MBOX_' || true)
    if [ "${NU}" -eq 0 ] && [ "${NM_}" -eq 0 ]; then
        echo "  [PASS] am_sd_rpi4.c makes no print and no mailbox call"
    else
        echo "  [FAIL] am_sd_rpi4.c makes ${NU} print and ${NM_} mailbox reference(s) (spec §1.1: no print inside this unit)"
        FAIL=1
    fi
fi
# R0463 Gate 3 part 3 (specs/sd_storage_path.md §8.1 item 10, I-SD13): the
# image CARRIES the storage path. Nothing calls it until the wiring release,
# so src/hal/rpi4/CMakeLists.txt keeps it with -Wl,--undefined= on these five
# entry points. If that retention ever stops working, the two clauses above -
# the audio path making no storage call, and the block device never printing -
# would still pass while guarding a path the image does not contain, and the
# first real boot would find no storage at all. So it is asserted on the
# LINKED ELF, not on the sources.
#
# Only the five entry points are checked. FatFs's own f_* and the disk_*
# seam are reached from them and LTO is free to inline or internalise those
# symbols away; the "no undefined symbols at all" check above is what proves
# their references resolved.
if [ "${HAVE_NM}" = 1 ]; then
echo "=== Checking the image carries the storage path (R0463, spec §8.1 item 10) ==="
#
# R0463 Gate 3 part 4: the BLOCK DEVICE's entry points join the list. It is in
# the image from this part (src/hal/rpi4/CMakeLists.txt), and the Kickstart
# stage calls it for real - but this same check runs on images whose stage is
# compiled out (every non-Kickstart configuration), where the retention is
# still the only thing carrying the path. One list, asserted on both.
R0463_MISSING=""
for s in am_storage_list am_storage_load am_storage_status am_storage_writeback \
         am_storage_error_name am_sd_rpi4_init am_sd_rpi4_read am_sd_rpi4_write \
         am_sd_rpi4_set_wait_hook am_sd_rpi4_read_as_found am_sd_rpi4_error_name; do
    if ! "${NM}" "${ELF}" 2>/dev/null | grep -qE "^[0-9a-f]+ [Tt] ${s}\$"; then
        R0463_MISSING="${R0463_MISSING} ${s}"
    fi
done
if [ -z "${R0463_MISSING}" ]; then
    echo "  [PASS] all eleven storage and block-device entry points are defined in the image (-Wl,--undefined= held)"
else
    echo "  [FAIL] the image does not define:${R0463_MISSING} - the storage path was dropped from the link (spec §8.1 items 10, 13)"
    FAIL=1
fi
fi

# ------------------------------------------------------------------
# R0463 Gate 3 part 4 (spec §8.1 item 13, §5.1 I-SD16, §5.2 I-SD17;
# ADR-0059 D3). THE STAGE'S WIRING, source-level, because main.c cannot be
# linked hosted - it is freestanding and MMIO-bound, which is why
# tools/check_rpi4_driver_syntax.sh only syntax-checks it. Three properties
# that no host test can reach and that a capture would reveal only after a
# board sitting has been spent:
#   (a) the load runs inside ks_on_start BEFORE gov_prime() - after it, the
#       ADR-0056 D8 counters and the governor would already be primed and the
#       stop would fall inside a ratified instrument's window;
#   (b) the write-back is reachable only from ks_on_status, under a window
#       constant of 65, with the static assertion that keeps it above the
#       t = 60 s D8 run end;
#   (c) the storage driver's wait hook is installed (ADR-0059 D3 item 2),
#       without which every card stop starves the PWM FIFO.
# ------------------------------------------------------------------
echo "=== Checking the storage stage's wiring (R0463, spec §8.1 item 13) ==="
MAINC="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/main.c"
if [ ! -f "${MAINC}" ]; then
    echo "  [FAIL] main.c not found"
    FAIL=1
else
    # [R0571, ADR-0092 D11, RATIFIED by Francesco 2026-11-24; spec 11.5] main.c is read in THE IMAGE'S OWN VIEW of AM_EXT_DRIVES: an image
    # with the external drives' statics (g_xd_medium in its symbols) is read with the option defined, every other image with it undefined,
    # so a default image's clauses, counts and lines are today's. In both views the `_rec` spellings are counted with the unit-less ones.
    XD_IMG=0
    if [ "${HAVE_NM}" = 1 ] && "${NM}" "${ELF}" 2>/dev/null | awk '{ print $3 }' | grep -qE '^g_xd_medium(\.|$)'; then XD_IMG=1; fi
    MCODE=$(perl -e 'my $d = $ARGV[1]; open(my $f, "<", $ARGV[0]) or die; my @st; my $act = 1;
        while (my $l = <$f>) {
            if ($l =~ /^\s*#\s*(ifdef|ifndef)\s+AM_EXT_DRIVES\b/) { my $c = ($1 eq "ifdef") ? $d : !$d; push @st, [1, $act, $c]; $act = $act && $c; print "\n"; next; }
            if ($l =~ /^\s*#\s*(if|ifdef|ifndef)\b/) { push @st, [0]; print($act ? $l : "\n"); next; }
            if ($l =~ /^\s*#\s*else\b/ && @st && $st[-1][0]) { my $s = $st[-1]; $act = $s->[1] && !$s->[2]; print "\n"; next; }
            if ($l =~ /^\s*#\s*endif\b/ && @st) { my $s = pop @st; if ($s->[0]) { $act = $s->[1]; print "\n"; next; } }
            print($act ? $l : "\n");
        }' "${MAINC}" "${XD_IMG}" | sed -e 's://.*$::' | perl -0777 -pe 's{/\*.*?\*/}{}gs')
    KSSTART=$(printf '%s\n' "${MCODE}" | awk '/^static void ks_on_start/,/^}/')
    L_LOAD=$(printf '%s\n' "${KSSTART}" | grep -n 'ks_storage_load' | head -1 | cut -d: -f1)
    L_PRIME=$(printf '%s\n' "${KSSTART}" | grep -n 'gov_prime' | head -1 | cut -d: -f1)
    if [ -n "${L_LOAD}" ] && [ -n "${L_PRIME}" ] && [ "${L_LOAD}" -lt "${L_PRIME}" ]; then
        echo "  [PASS] the load runs inside ks_on_start BEFORE gov_prime() (ADR-0059 D3)"
    else
        echo "  [FAIL] ks_on_start does not call the storage load before gov_prime() (load='${L_LOAD}' prime='${L_PRIME}')"
        FAIL=1
    fi
    # R0479: TWO call sites now, not one, and the clause is TIGHTENED rather
    # than loosened - it names both. The boot load in ks_on_start, and the
    # swap's load in ks_disk_swap. A THIRD still fails, which is what this
    # clause was always for.
    # R0525 (ADR-0068 A2, spec 5.1): the same two places, one level up. The
    # card is READ by exactly one call, am_storage_load inside ks_card_load,
    # which the disk unit reaches only through am_disk_io_load; THAT is called
    # from the boot load and from ks_disk_swap and nowhere else. A second
    # route to the card's read, or a third call of the unit's load, fails.
    NLOADCALL=$(printf '%s\n' "${MCODE}" | grep -cE 'am_storage_load(_rec)?\(' || true)
    KSCARDLOAD=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_card_load\(/,/^}/')
    NLOAD_CARD=$(printf '%s\n' "${KSCARDLOAD}" | grep -cE 'am_storage_load(_rec)?\(' || true)
    KSSWAP=$(printf '%s\n' "${MCODE}" | awk '/^static am_dm_outcome_t ks_disk_swap/,/^}/')
    NDIO_LOAD=$(printf '%s\n' "${MCODE}" | grep -c 'am_disk_io_load(' || true)
    NDIO_SWAP=$(printf '%s\n' "${KSSWAP}" | grep -c 'am_disk_io_load(' || true)
    # [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-6.1: the ROM's read] the Kickstart ROM is read by am_storage_read_rom once, inside ks_rom_step, and the
    # card stop ks_card_stop holds the card's initialisation (am_sd_rpi4_init) once; no other function of main.c reads the card's ROM file
    KSROMSTEP=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_rom_step\(/,/^}/')
    KSCARDSTOP=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_card_stop\(/,/^}/')
    NROM=$(printf '%s\n' "${MCODE}" | grep -c 'am_storage_read_rom(' || true)
    NROM_S=$(printf '%s\n' "${KSROMSTEP}" | grep -c 'am_storage_read_rom(' || true)
    NSDI_C=$(printf '%s\n' "${KSCARDSTOP}" | grep -c 'am_sd_rpi4_init(' || true)
    if [ "${NROM}" -eq 1 ] && [ "${NROM_S}" -eq 1 ] && [ "${NSDI_C}" -eq 1 ]; then
        echo "  [PASS] [R0592] the Kickstart ROM is read once, by am_storage_read_rom inside ks_rom_step, and the card is initialised once, inside ks_card_stop (ADR-0097 D3, D5)"
    else
        echo "  [FAIL] [R0592] am_storage_read_rom ${NROM} time(s), ${NROM_S} in ks_rom_step (want 1, 1); am_sd_rpi4_init ${NSDI_C} time(s) in ks_card_stop (want 1)"
        FAIL=1
    fi
    if [ "${XD_IMG}" -eq 1 ]; then
        # [R0571, spec 11.5] the XD routes: the card is read by am_storage_load in ks_card_load and am_storage_load_rec in ks_card_load_u
        # and nowhere else; am_disk_io_load at three places: the boot load, ks_disk_swap and the power-on loop (ks_xd_poweron)
        KSCARDLOADU=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_card_load_u\(/,/^}/')
        NLOAD_CARDU=$(printf '%s\n' "${KSCARDLOADU}" | grep -c 'am_storage_load_rec(' || true)
        KSPON=$(printf '%s\n' "${MCODE}" | awk '/^static void ks_xd_poweron\(/,/^}/')
        NDIO_PON=$(printf '%s\n' "${KSPON}" | grep -c 'am_disk_io_load(' || true)
        if [ "${NLOADCALL}" -eq 2 ] && [ "${NLOAD_CARD}" -eq 1 ] && [ "${NLOAD_CARDU}" -eq 1 ] && [ "${NDIO_LOAD}" -eq 3 ] && [ "${NDIO_SWAP}" -eq 1 ] && [ "${NDIO_PON}" -eq 1 ]; then
            echo "  [PASS] [R0571] the card is read by am_storage_load in ks_card_load and am_storage_load_rec in ks_card_load_u only, which the disk unit reaches through am_disk_io_load, called from the boot load, ks_disk_swap and the power-on loop (ADR-0092 D11)"
        else
            echo "  [FAIL] [R0571] XD view: am_storage_load(_rec) ${NLOADCALL} time(s), ${NLOAD_CARD} in ks_card_load, ${NLOAD_CARDU} in ks_card_load_u (want 2, 1, 1); am_disk_io_load ${NDIO_LOAD} time(s), ${NDIO_SWAP} in ks_disk_swap, ${NDIO_PON} in ks_xd_poweron (want 3, 1, 1)"
            FAIL=1
        fi
        KSBOOT=$(printf '%s\n' "${MCODE}" | awk '/^static void ks_xd_boot_stop\(/,/^}/')
        KSGEST=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_xd_gesture_refused\(/,/^}/')
        NCFG=$(printf '%s\n' "${MCODE}" | grep -c 'am_storage_read_config(' || true)
        NCFG_B=$(printf '%s\n' "${KSBOOT}" | grep -c 'am_storage_read_config(' || true)
        NID=$(printf '%s\n' "${MCODE}" | grep -c 'am_storage_identify(' || true)
        NID_P=$(printf '%s\n' "${KSPON}" | grep -c 'am_storage_identify(' || true)
        NID_G=$(printf '%s\n' "${KSGEST}" | grep -c 'am_storage_identify(' || true)
        # [Amended by R0572 (ADR-0086 A3.7, RATIFIED by Francesco 2026-11-25; spec 5.2): a THIRD site, the menu's one-image check ks_dm_ident_check]
        KSMENU=$(printf '%s\n' "${MCODE}" | awk '/^static am_dm_outcome_t ks_dm_ident_check\(/,/^}/')
        NID_M=$(printf '%s\n' "${KSMENU}" | grep -c 'am_storage_identify(' || true)
        if [ "${NCFG}" -eq 1 ] && [ "${NCFG_B}" -eq 1 ] && [ "${NID}" -eq 3 ] && [ "${NID_P}" -eq 1 ] && [ "${NID_G}" -eq 1 ] && [ "${NID_M}" -eq 1 ]; then
            echo "  [PASS] [R0571, R0572] the configuration is read once, in the boot stop, and a file is identified at three sites, the power-on loop, the gesture's check and the menu's check (ADR-0092 D11; ADR-0086 A3.7)"
        else
            echo "  [FAIL] [R0571, R0572] am_storage_read_config ${NCFG} time(s), ${NCFG_B} in ks_xd_boot_stop (want 1, 1); am_storage_identify ${NID} time(s), ${NID_P} in ks_xd_poweron, ${NID_G} in ks_xd_gesture_refused, ${NID_M} in ks_dm_ident_check (want 3, 1, 1, 1)"
            FAIL=1
        fi
    elif [ "${NLOADCALL}" -eq 1 ] && [ "${NLOAD_CARD}" -eq 1 ] && [ "${NDIO_LOAD}" -eq 2 ] && [ "${NDIO_SWAP}" -eq 1 ]; then
        echo "  [PASS] the card is read by exactly one call, am_storage_load inside ks_card_load, which the disk unit reaches only through am_disk_io_load, called from exactly two named places: the boot load and ks_disk_swap (R0479, ADR-0068 A2)"
    else
        echo "  [FAIL] main.c calls am_storage_load ${NLOADCALL} time(s), ${NLOAD_CARD} of them in ks_card_load (want 1 and 1); am_disk_io_load ${NDIO_LOAD} time(s), ${NDIO_SWAP} of them in ks_disk_swap (want 2 and 1)"
        FAIL=1
    fi

    KSSTATUS=$(printf '%s\n' "${MCODE}" | awk '/^static void ks_on_status/,/^}/')
    NWB_ALL=$(printf '%s\n' "${MCODE}" | grep -c 'am_storage_writeback(' || true)
    NWB_ST=$(printf '%s\n' "${KSSTATUS}" | grep -c 'am_storage_writeback(' || true)
    # R0482 (ADR-0059 Amendment A3): the card is reached by EXACTLY ONE call,
    # am_storage_write_sectors, and only from ks_write_through (R0525, spec
    # 5.2: from ks_card_write, which the disk unit reaches only through
    # am_disk_io_persist, called once, in ks_persist). The whole-image
    # FatFs write-back is unreached from this file: the periodic backstop is
    # retired (the board measured it at 355 ms to rewrite an image already
    # current) and the swap's call is gone (it carried the periodic policy's
    # guards and printed `refused not-due` on the board). A write-back that
    # reappears here, or a second route to the card, fails this clause.
    KSCW=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_card_write\(/,/^}/')
    NWS_ALL=$(printf '%s\n' "${MCODE}" | grep -cE 'am_storage_write_sectors(_rec)?\(' || true)
    NWS_CW=$(printf '%s\n' "${KSCW}" | grep -cE 'am_storage_write_sectors(_rec)?\(' || true)
    NPERSIST=$(printf '%s\n' "${MCODE}" | grep -c 'am_disk_io_persist(' || true)
    if [ "${XD_IMG}" -eq 1 ]; then
        # [R0571, spec 11.5] the XD route: am_storage_write_sectors in ks_card_write and _rec in ks_card_write_u only; am_disk_io_persist in
        # ks_persist and the per-drive ks_xd_persist_unit only
        KSCWU=$(printf '%s\n' "${MCODE}" | awk '/^static int ks_card_write_u\(/,/^}/')
        NWS_CWU=$(printf '%s\n' "${KSCWU}" | grep -c 'am_storage_write_sectors_rec(' || true)
        KSPU=$(printf '%s\n' "${MCODE}" | awk '/^static void ks_xd_persist_unit\(/,/^}/')
        NPERS_U=$(printf '%s\n' "${KSPU}" | grep -c 'am_disk_io_persist(' || true)
        if [ "${NWB_ALL}" -eq 0 ] && [ "${NWS_ALL}" -eq 2 ] && [ "${NWS_CW}" -eq 1 ] && [ "${NWS_CWU}" -eq 1 ] && [ "${NPERSIST}" -eq 2 ] && [ "${NPERS_U}" -eq 1 ]; then
            echo "  [PASS] [R0571] the card is written from ks_card_write and ks_card_write_u only, which the disk unit reaches through am_disk_io_persist, in ks_persist and ks_xd_persist_unit; the whole-image write-back is unreached (ADR-0092 D11)"
        else
            echo "  [FAIL] [R0571] XD view: am_storage_writeback ${NWB_ALL} (want 0); am_storage_write_sectors(_rec) ${NWS_ALL}, ${NWS_CW} in ks_card_write, ${NWS_CWU} in ks_card_write_u (want 2, 1, 1); am_disk_io_persist ${NPERSIST}, ${NPERS_U} in ks_xd_persist_unit (want 2, 1)"
            FAIL=1
        fi
    elif [ "${NWB_ALL}" -eq 0 ] && [ "${NWS_ALL}" -eq 1 ] && [ "${NWS_CW}" -eq 1 ] && [ "${NPERSIST}" -eq 1 ]; then
        echo "  [PASS] the card is written from exactly one place: am_storage_write_sectors inside ks_card_write, which the disk unit reaches only through am_disk_io_persist, called once, in ks_persist (R0482, ADR-0068 A2); the whole-image write-back is unreached"
    else
        echo "  [FAIL] am_storage_writeback appears ${NWB_ALL} time(s) in main.c (want 0); am_storage_write_sectors ${NWS_ALL} time(s), ${NWS_CW} of them in ks_card_write (want 1 and 1); am_disk_io_persist ${NPERSIST} time(s) (want 1)"
        FAIL=1
    fi
    NWIN=$(printf '%s\n' "${MCODE}" | grep -cE '#[[:space:]]*define[[:space:]]+AM_KS_WRITEBACK_FIRST_SECONDS[[:space:]]+65u' || true)
    NASSERT=$(printf '%s\n' "${MCODE}" | grep -c 'AM_KS_WRITEBACK_FIRST_SECONDS > AM_KS_D8_RUN_END_SECONDS' || true)
    if [ "${NWIN}" -eq 1 ] && [ "${NASSERT}" -eq 1 ]; then
        echo "  [PASS] the write-back window is 65 s, asserted above ADR-0056 D8's t = 60 s run end"
    else
        echo "  [FAIL] the 65 s window (${NWIN}) or its static assertion against the D8 run end (${NASSERT}) is missing"
        FAIL=1
    fi
    # R0474: the hook now installs hal_wait_cb, which feeds the audio AND
    # drains the UART - every core wait does both. The clause used to pin
    # the NAME audio_drain_cb as a proxy for the intent its own message
    # states; it now checks the intent itself, which is strictly stronger:
    # the hook is installed, and what it installs still feeds the audio.
    NHOOK=$(printf '%s\n' "${MCODE}" | grep -cE 'am_sd_rpi4_set_wait_hook\((audio_drain_cb|hal_wait_cb)' || true)
    NFEED=$(printf '%s\n' "${MCODE}" | awk '/^static void hal_wait_cb\(void \*ctx\)/,/^}/' | grep -c 'audio_drain_cb(ctx)' || true)
    if [ "${NHOOK}" -eq 1 ] && [ "${NFEED}" -eq 1 ]; then
        echo "  [PASS] the storage driver's wait hook is installed and feeds the audio drain (ADR-0059 D3 item 2)"
    else
        echo "  [FAIL] main.c installs the storage wait hook ${NHOOK} time(s) (want 1) and what it installs feeds the audio ${NFEED} time(s) (want 1)"
        FAIL=1
    fi
fi

# ------------------------------------------------------------------
# R0456 (ADR-0052 Amendment A1.1/A1.5). LTO inlines am_fb_rpi4_flip into
# its one caller (main.c's gov_present_and_track), so the DISASSEMBLY
# carries no function boundary to check against - this is source-level,
# on am_fb_rpi4.c itself. A1.1: "the flip presents only what is in RAM"
# depends on the clean running before the single-buffer fallback's early
# return AND before the mailbox post, on every path, by construction; a
# clean added anywhere else (or removed) is a silent regression back to
# G4T-F1 (the stale-cache streaks). RPI4_FB_SRC lets Gate 4 point this
# clause at a scratch MUTATED copy without touching the tracked file, to
# prove the clause actually bites (the mutation pair, gate4_host_result.md).
# ------------------------------------------------------------------
echo "=== Checking am_fb_rpi4_flip cleans before its early return / mailbox post (R0456, ADR-0052 A1.1) ==="
FB="${RPI4_FB_SRC:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/am_fb_rpi4.c}"
if [ ! -f "${FB}" ]; then
    echo "  [FAIL] ${FB} not found"
    FAIL=1
else
    # Comments stripped first (the same discipline as the audio-drain check
    # above) so a comment describing the right order cannot fake a PASS,
    # then just am_fb_rpi4_flip's own body is extracted.
    BODY=$(sed -e 's://.*$::' "${FB}" | perl -0777 -pe 's{/\*.*?\*/}{}gs' \
           | awk '/^void am_fb_rpi4_flip\(/,/^}/')
    if [ -z "${BODY}" ]; then
        echo "  [FAIL] am_fb_rpi4_flip not found in ${FB}"
        FAIL=1
    else
        L_CLEAN=$(printf '%s\n' "${BODY}" | grep -n 'fb_clean_lines(' | head -1 | cut -d: -f1)
        L_FALLBACK=$(printf '%s\n' "${BODY}" | grep -n '!fb->double_buffered' | head -1 | cut -d: -f1)
        L_POST=$(printf '%s\n' "${BODY}" | grep -n 'fb_post_virt_offset(' | head -1 | cut -d: -f1)
        if [ -z "${L_CLEAN}" ]; then
            echo "  [FAIL] am_fb_rpi4_flip has no fb_clean_lines( call - the clean was removed"
            FAIL=1
        elif [ -z "${L_FALLBACK}" ] || [ -z "${L_POST}" ]; then
            echo "  [FAIL] am_fb_rpi4_flip is missing its single-buffer branch or its mailbox post"
            FAIL=1
        elif [ "${L_CLEAN}" -lt "${L_FALLBACK}" ] && [ "${L_CLEAN}" -lt "${L_POST}" ]; then
            echo "  [PASS] am_fb_rpi4_flip cleans (line ${L_CLEAN}) before its single-buffer early return (line ${L_FALLBACK}) and before the mailbox post (line ${L_POST})"
        else
            echo "  [FAIL] am_fb_rpi4_flip cleans at line ${L_CLEAN} - after the single-buffer return (line ${L_FALLBACK}) or the mailbox post (line ${L_POST})"
            FAIL=1
        fi
    fi
fi

# ------------------------------------------------------------------
# R0454 (ADR-0056 A3.5, RATIFIED 2026-09-12). Three clauses on the
# controller's instrument window:
#   (a) am_audio_rs_window.c is PURE - no MMIO, no system register. That
#       is what lets the host test above compile it, and it is asserted
#       here rather than asserted in a comment;
#   (b) print_d8_line prints A3's fields FROM THE SNAPSHOT (d->rs.), never
#       from the live window, because Kickstart's stage runs on after its
#       declared run end;
#   (c) the signed fields - the leads and q_dl - go through put_signed.
#       put_dec takes a uint64_t, so a negative lead (a Kickstart status
#       field is about -10 ms) would print as a twenty-digit number.
# ------------------------------------------------------------------
echo "=== Checking the controller's instrument window (R0454, ADR-0056 A3.5) ==="
RSW="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/am_audio_rs_window.c"
MAINC="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/src/hal/rpi4/main.c"
if [ ! -f "${RSW}" ] || [ ! -f "${MAINC}" ]; then
    echo "  [FAIL] am_audio_rs_window.c or main.c not found"
    FAIL=1
else
    RSWCODE=$(sed -e 's://.*$::' "${RSW}" | perl -0777 -pe 's{/\*.*?\*/}{}gs')
    NIMP=$(printf '%s\n' "${RSWCODE}" | grep -cE 'MMIO32|__asm__|mrs |cntpct|cntfrq' || true)
    if [ "${NIMP}" -eq 0 ]; then
        echo "  [PASS] am_audio_rs_window.c is pure (no MMIO32, no system register, no asm)"
    else
        echo "  [FAIL] am_audio_rs_window.c makes ${NIMP} impure reference(s) - the host test compiles this file"
        FAIL=1
    fi
    BODY=$(sed -e 's://.*$::' "${MAINC}" | perl -0777 -pe 's{/\*.*?\*/}{}gs' \
           | awk '/^static void print_d8_line\(/,/^}/')
    if [ -z "${BODY}" ]; then
        echo "  [FAIL] print_d8_line not found in main.c"
        FAIL=1
    else
        MISS=""
        for F in step_end step_mean5 lead_min5_us lead_at_step_min5_us lead_end_us qdl_min5 qdl_max5 qdl_dmax5; do
            printf '%s\n' "${BODY}" | grep -q "rs\.${F}" || MISS="${MISS} ${F}"
        done
        printf '%s\n' "${BODY}" | grep -q 'window_drops' || MISS="${MISS} window_drops"
        NLIVE=$(printf '%s\n' "${BODY}" | grep -c 'g_audio\.rs\.' || true)
        NSIGNED=$(printf '%s\n' "${BODY}" | grep -c 'put_signed(' || true)
        if [ -n "${MISS}" ]; then
            echo "  [FAIL] print_d8_line does not print:${MISS}"
            FAIL=1
        else
            echo "  [PASS] print_d8_line prints every A3 field of the snapshot"
        fi
        if [ "${NLIVE}" -eq 0 ]; then
            echo "  [PASS] print_d8_line reads the snapshot, never the live window"
        else
            echo "  [FAIL] print_d8_line reads the live window ${NLIVE} time(s) - Kickstart runs on after its run end"
            FAIL=1
        fi
        if [ "${NSIGNED}" -ge 5 ]; then
            echo "  [PASS] the signed fields go through put_signed (${NSIGNED} calls)"
        else
            echo "  [FAIL] print_d8_line makes only ${NSIGNED} put_signed call(s) - a negative lead would print through put_dec"
            FAIL=1
        fi
    fi
fi

echo "=== Checking the embedded guest image (R0375) ==="
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FROZEN="${HERE}/tests/execution/frozen/rulez68k.bin"
HEADER="${HERE}/src/hal/rpi4/guest_image.h"
if [ ! -f "${FROZEN}" ] || [ ! -f "${HEADER}" ]; then
    echo "  [FAIL] frozen guest binary or generated header missing"
    FAIL=1
else
    WANT=$(sha256sum "${FROZEN}" | cut -d' ' -f1)
    GOT=$(grep -oE '^ \* sha256: [0-9a-f]{64}' "${HEADER}" | awk '{print $3}')
    if [ "${WANT}" = "${GOT}" ]; then
        echo "  [PASS] guest_image.h carries the frozen binary's hash (${WANT})"
    else
        echo "  [FAIL] guest_image.h hash '${GOT}' != frozen binary '${WANT}'"
        echo "         regenerate with: tools/embed_guest.py ${FROZEN} ${HEADER}"
        FAIL=1
    fi
    RECORDED=$(cat "${HERE}/tests/execution/frozen/rulez68k.bin.sha256" 2>/dev/null)
    if [ "${RECORDED}" = "${WANT}" ]; then
        echo "  [PASS] the frozen binary still matches its recorded hash"
    else
        echo "  [FAIL] the frozen binary has changed since it was recorded"
        FAIL=1
    fi
fi

exit ${FAIL}
