#!/usr/bin/env bash
#
# check_fatfs_vendoring.sh - R0463 (ADR-0060 S3.2, S3.3; ADR-0059 D9).
#
# FatFs is the first decided third-party code in the kernel image. This
# check holds it to the pin:
#   1. the vendored file set is exactly the pinned one (no ffsystem.c, no
#      diskio.c, nothing added);
#   2. every upstream-or-derived file matches PIN.sha256, and PIN.sha256's
#      ff.c equals the hash the ratified evaluation recorded;
#   3. .gitattributes keeps third_party/** free of end-of-line conversion;
#   4. ffconf.h, the one project-owned file, defines exactly upstream's
#      options, carries an "AMINDS:" reason comment above every #define that
#      differs from upstream and above every option ADR-0060 S3.2 (and
#      ADR-0059 D4) lists, and holds the pinned value of each;
#   5. ff.c and ffunicode.c compile with the kernel's flags, and leave
#      exactly the undefined symbols the evaluation measured;
#   6. freestanding.c defines memcmp, memcpy, memset and strchr, and none of
#      the four calls itself (ADR-0060 Register: "the disassembly check that
#      these functions never call themselves").
#
# Every tool it uses is checked first: a check that silently lacks its tools
# passes vacuously (PLATFORM_INPUT_MILESTONE_STATE.md, the
# check_rpi4_boot_image.sh row).
#
# AMINDS_CHECK_ROOT points it at another tree (a mutated scratch copy, to
# prove a clause bites).
set -u
ROOT="${AMINDS_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
FT="${ROOT}/third_party/fatfs"
EVAL="${ROOT}/releases/R0463_SD_Storage_Path/docs/sources/fatfs_r016_evaluation.txt"
CC="${CC:-cc}"
FAIL=0
pass() { echo "  [PASS] $1"; }
fail() { echo "  [FAIL] $1"; FAIL=1; }

echo "=== FatFs vendoring (R0463, ADR-0060 S3.2) ==="

MISSING=""
for t in sha256sum awk sort diff grep sed find mktemp nm objdump uname "${CC}"; do
    command -v "${t}" >/dev/null 2>&1 || MISSING="${MISSING} ${t}"
done
if [ -n "${MISSING}" ]; then
    fail "required tool(s) not found:${MISSING} - refusing to pass vacuously"
    exit 1
fi

# --- 1. the file set ----------------------------------------------------
WANT=$(printf '%s\n' LICENSE.txt PIN.sha256 README.aminds.txt diskio.h ff.c ff.h \
       ffconf.h ffunicode.c upstream/ffconf.h | LC_ALL=C sort | tr '\n' ' ')
HAVE=$(cd "${FT}" 2>/dev/null && find . -type f | sed 's|^\./||' | LC_ALL=C sort | tr '\n' ' ')
if [ "${HAVE}" = "${WANT}" ]; then
    pass "third_party/fatfs holds exactly the pinned file set (no ffsystem.c, no diskio.c)"
else
    fail "third_party/fatfs file set differs: have [${HAVE}] want [${WANT}]"
fi

# --- 2. the hashes ------------------------------------------------------
PINNED=$(awk '{print $2}' "${FT}/PIN.sha256" 2>/dev/null | LC_ALL=C sort | tr '\n' ' ')
PWANT=$(printf '%s\n' LICENSE.txt diskio.h ff.c ff.h ffunicode.c upstream/ffconf.h | LC_ALL=C sort | tr '\n' ' ')
if [ "${PINNED}" = "${PWANT}" ]; then
    pass "PIN.sha256 pins exactly the six upstream-or-derived files"
else
    fail "PIN.sha256 pins [${PINNED}], want [${PWANT}]"
fi
if (cd "${FT}" && sha256sum --strict --check --quiet PIN.sha256) >/dev/null 2>&1; then
    pass "every pinned file matches its sha256"
else
    fail "a pinned file does not match PIN.sha256:"
    (cd "${FT}" && sha256sum --check PIN.sha256 2>&1 | grep -v ': OK$' | sed 's/^/      /')
fi
EVAL_FFC=$(grep -A1 'ff.c after both patches' "${EVAL}" 2>/dev/null | grep -oE '[0-9a-f]{64}' | head -1)
PIN_FFC=$(awk '$2 == "ff.c" {print $1}' "${FT}/PIN.sha256" 2>/dev/null)
if [ -n "${EVAL_FFC}" ] && [ "${EVAL_FFC}" = "${PIN_FFC}" ]; then
    pass "PIN.sha256's ff.c is the evaluation's recorded ff.c (${PIN_FFC})"
else
    fail "PIN.sha256's ff.c '${PIN_FFC}' is not the evaluation's '${EVAL_FFC}'"
fi

# --- 3. .gitattributes --------------------------------------------------
if grep -qxF 'third_party/** -text' "${ROOT}/.gitattributes" 2>/dev/null; then
    pass ".gitattributes carries 'third_party/** -text'"
else
    fail ".gitattributes does not carry the line 'third_party/** -text'"
fi

# --- 4. ffconf.h --------------------------------------------------------
# NAME<TAB>VALUE for every #define, trailing comment removed, blanks squeezed.
defs() {
    awk '/^#define[ \t]+/ {
            line = $0; sub(/\/\*.*$/, "", line)
            sub(/^#define[ \t]+[A-Za-z0-9_]+/, "", line)
            gsub(/^[ \t]+|[ \t]+$/, "", line); gsub(/[ \t]+/, " ", line)
            print $2 "\t" line }' "$1"
}
UP="${FT}/upstream/ffconf.h"
PR="${FT}/ffconf.h"
if [ ! -f "${UP}" ] || [ ! -f "${PR}" ]; then
    fail "ffconf.h or upstream/ffconf.h missing"
else
    if [ "$(defs "${UP}" | cut -f1 | LC_ALL=C sort)" = "$(defs "${PR}" | cut -f1 | LC_ALL=C sort)" ]; then
        pass "ffconf.h defines exactly upstream's options"
    else
        fail "ffconf.h adds or removes a #define relative to upstream/ffconf.h"
    fi
    # A reason is an "AMINDS:" line in the comment block directly above a
    # run of #defines (no blank line in between).
    REASONED=$(awk '/^[ \t]*$/ { flag = 0; next }
                    /AMINDS:/  { flag = 1 }
                    /^#define[ \t]+/ { print $2 "\t" flag }' "${PR}")
    LISTED="FF_FS_READONLY FF_MIN_SS FF_MAX_SS FF_LBA64 FF_FS_EXFAT FF_FS_REENTRANT FF_FS_LOCK FF_FS_TINY FF_FS_NORTC FF_NORTC_MON FF_NORTC_MDAY FF_NORTC_YEAR FF_USE_FASTSEEK"
    NR_BAD=""
    NCHANGED=0
    while IFS=$'\t' read -r name value; do
        upv=$(defs "${UP}" | awk -F'\t' -v n="${name}" '$1 == n {print $2}')
        need=0
        if [ "${upv}" != "${value}" ]; then need=1; NCHANGED=$((NCHANGED + 1)); fi
        case " ${LISTED} " in *" ${name} "*) need=1;; esac
        has=$(printf '%s\n' "${REASONED}" | awk -F'\t' -v n="${name}" '$1 == n {print $2}')
        if [ "${need}" -eq 1 ] && [ "${has}" != "1" ]; then NR_BAD="${NR_BAD} ${name}"; fi
    done < <(defs "${PR}")
    if [ -z "${NR_BAD}" ]; then
        pass "every changed #define (${NCHANGED}) and every listed option carries an AMINDS: reason"
    else
        fail "no AMINDS: reason comment above:${NR_BAD}"
    fi
    # The pinned configuration (ADR-0060 S2 "Build check", S3.2; ADR-0059 D4).
    PIN_VALUES="FFCONF_DEF=80386 FF_FS_READONLY=0 FF_USE_FASTSEEK=0 FF_CODE_PAGE=437 FF_USE_LFN=1 FF_MIN_SS=512 FF_MAX_SS=512 FF_LBA64=0 FF_FS_TINY=0 FF_FS_EXFAT=0 FF_FS_NORTC=1 FF_FS_LOCK=0 FF_FS_REENTRANT=0"
    BADV=""
    for kv in ${PIN_VALUES}; do
        k="${kv%%=*}"; v="${kv#*=}"
        got=$(defs "${PR}" | awk -F'\t' -v n="${k}" '$1 == n {print $2}')
        [ "${got}" = "${v}" ] || BADV="${BADV} ${k}=${got}(want ${v})"
    done
    if [ -z "${BADV}" ]; then
        pass "ffconf.h holds the pinned values (LFN 1 on the BSS, NORTC, 512-byte sectors, no exFAT/LBA64/lock/re-entrancy)"
    else
        fail "ffconf.h departs from the pinned configuration:${BADV}"
    fi
fi

# --- 5. the kernel's flags ----------------------------------------------
# src/hal/rpi4/CMakeLists.txt: C17 with GNU extensions (CMAKE_C_EXTENSIONS is
# not turned off there), -Wall -Wextra -Werror -ffreestanding -fno-builtin
# -mgeneral-regs-only -O3 -mcpu=cortex-a72, plus -flto. The host compiler
# stands in for aarch64-none-elf-gcc; R0463 Gate 3 also ran the real one.
if [ "$(uname -m)" != "aarch64" ]; then
    fail "the kernel-flag build needs an AArch64 host (-mgeneral-regs-only, -mcpu=cortex-a72); this host is $(uname -m)"
else
    TMP=$(mktemp -d)
    trap 'rm -rf "${TMP}"' EXIT
    KFLAGS="-std=gnu17 -Wall -Wextra -Werror -ffreestanding -fno-builtin -mgeneral-regs-only -O3 -mcpu=cortex-a72"
    OK=1
    for f in ff.c ffunicode.c; do
        if ! "${CC}" ${KFLAGS} -I "${FT}" -c "${FT}/${f}" -o "${TMP}/${f%.c}.o" 2>"${TMP}/err"; then
            OK=0; fail "${f} does not compile with the kernel's flags:"; sed 's/^/      /' "${TMP}/err"
        fi
    done
    if ! "${CC}" ${KFLAGS} -flto -I "${FT}" -c "${FT}/ff.c" -o "${TMP}/ff_lto.o" 2>"${TMP}/err"; then
        OK=0; fail "ff.c does not compile with the kernel's flags plus -flto:"; sed 's/^/      /' "${TMP}/err"
    fi
    if [ "${OK}" -eq 1 ]; then
        pass "ff.c and ffunicode.c compile clean with the kernel's flags (and ff.c with -flto)"
        UNDEF=$(nm "${TMP}/ff.o" "${TMP}/ffunicode.o" 2>/dev/null | awk '$1 == "U" {print $2}' | LC_ALL=C sort -u)
        DEFD=$(nm --defined-only "${TMP}/ff.o" "${TMP}/ffunicode.o" 2>/dev/null | awk 'NF == 3 {print $3}' | LC_ALL=C sort -u)
        EXT=$(LC_ALL=C comm -23 <(printf '%s\n' "${UNDEF}") <(printf '%s\n' "${DEFD}") | tr '\n' ' ')
        WANTU="disk_initialize disk_ioctl disk_read disk_status disk_write memcmp memcpy memset strchr "
        if [ "${EXT}" = "${WANTU}" ]; then
            pass "their only external references are the five disk_* functions and memcmp, memcpy, memset, strchr"
        else
            fail "external references are [${EXT}], the evaluation measured [${WANTU}]"
        fi
    fi

    # --- 6. freestanding.c ----------------------------------------------
    FS="${ROOT}/src/hal/rpi4/freestanding.c"
    if "${CC}" ${KFLAGS} -fno-tree-loop-distribute-patterns -c "${FS}" -o "${TMP}/fs.o" 2>"${TMP}/err"; then
        FSDEF=$(nm --defined-only "${TMP}/fs.o" | awk '$2 == "T" {print $3}' | LC_ALL=C sort | tr '\n' ' ')
        for fn in memcmp memcpy memset strchr; do
            case " ${FSDEF} " in
                *" ${fn} "*) ;;
                *) fail "freestanding.c does not define ${fn}";;
            esac
        done
        SELF=""
        for fn in memcmp memcpy memset strchr; do
            if objdump -d "${TMP}/fs.o" | awk "/^[0-9a-f]+ <${fn}>:/,/^\$/" \
               | grep -qE "(bl|b)[[:space:]]+[0-9a-f]+ <${fn}>"; then
                SELF="${SELF} ${fn}"
            fi
        done
        if [ -z "${SELF}" ]; then
            pass "freestanding.c defines memcmp, memcpy, memset and strchr, and none calls itself (non-LTO object, host objdump)"
        else
            fail "freestanding.c function(s) calling themselves:${SELF}"
        fi
    else
        fail "freestanding.c does not compile with the kernel's flags:"; sed 's/^/      /' "${TMP}/err"
    fi
fi

exit "${FAIL}"
