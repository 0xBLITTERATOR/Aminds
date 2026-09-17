#!/usr/bin/env bash
#
# check_disk_disclosure_spelling.sh
#
# R0469 (specs/disk_fifo_disclosure_counters.md §4, criteria B1-B3) -
# THE DISK FIFO'S TWO DISCLOSURES ARE PRINTED, AND THEIR CEILING IS
# PRINTED AS A CEILING.
#
# C-F1 (dsk_overflows) and C-F2 (dsk_underruns) have been maintained by
# am_chipset.c since R0464 and were printed by NOTHING until R0469, so
# their registered trigger - either counter above 0 - could not be
# satisfied or refuted by any capture. R0469 puts them on the Kickstart
# status line.
#
# WHY A SOURCE-LEVEL GUARD AND NOT A TEST. guest.c is compiled in the
# CROSS target only (src/hal/rpi4/CMakeLists.txt); the only file host
# targets take from src/hal/rpi4/ is am_storage_rpi4.c. No host run
# prints this line, so no host test can read it. That is exactly the case
# this repository already answers with a structural guard - see
# tests/check_display_window_spelling.sh, whose shape this follows.
#
# WHY IT MATTERS THAT THE CEILING IS RENDERED. Both counters saturate at
# exactly 65535: am_chipset.c increments each only while it is below
# 0xFFFF. A bare "65535" therefore cannot be told from an exact count, and
# a disclosure that cannot be read honestly is the defect R0469 removes.
# "65535+" reads as "65535 or more", which is what it means.
#
# It makes five checks, all COMMENT-BLIND - prose about the fields must be
# free to mention them, and a comment must not be able to satisfy a clause
# either. (That is R0460's lesson, quoted in the guard this one imitates:
# a verifier that passes on its own header proves nothing.)
#
#   (1) each field is printed exactly once in guest.c;
#   (2) each value goes through put_dec_width, so an ordinary value prints
#       as a plain number;
#   (3) each field is followed by its OWN == 0xFFFFu ceiling branch that
#       prints "+";
#   (4) both sit between max_step_cck and the on_status callback, so they
#       are with the other chipset fields and inside the same physical
#       line (ADR-0059 D3: the status line is not split);
#   (5) no other file prints these field names - one spelling, as
#       ADR-0037 D3 requires of anything crossing the layer boundary.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="${ROOT}/src/hal/rpi4/guest.c"
FAIL=0

echo "=== Checking the disk FIFO disclosures are printed, ceiling included (R0469) ==="

if [ ! -f "${SRC}" ]; then
    echo "  [FAIL] ${SRC} not found"
    exit 1
fi

# Comments stripped first, exactly as check_display_window_spelling.sh and
# check_rpi4_boot_image.sh do: prose is not code.
CODE=$(sed -e 's://.*$::' "${SRC}" | perl -0777 -pe 's{/\*.*?\*/}{}gs')

# (1) each field printed exactly once.
for F in dsk_overflows dsk_underruns; do
    N=$(printf '%s\n' "${CODE}" | grep -c "uart0_puts(\" ${F}=\")" || true)
    if [ "${N}" -eq 1 ]; then
        echo "  [PASS] ${F} is printed exactly once in guest.c"
    else
        echo "  [FAIL] guest.c prints ' ${F}=' ${N} time(s), want exactly 1"
        FAIL=1
    fi
done

# (2) the value goes through put_dec_width.
for F in dsk_overflows dsk_underruns; do
    if printf '%s\n' "${CODE}" | grep -q "put_dec_width((uint64_t)m->chipset\.${F}, 0)"; then
        echo "  [PASS] ${F} is rendered with put_dec_width"
    else
        echo "  [FAIL] ${F} is not rendered with put_dec_width((uint64_t)m->chipset.${F}, 0)"
        FAIL=1
    fi
done

# (3) each field has its OWN ceiling branch. The saturation value is read
# from the model's own guards (am_chipset.c increments while < 0xFFFFu), so
# a change there without a change here is caught by clause (3) failing.
for F in dsk_overflows dsk_underruns; do
    if printf '%s\n' "${CODE}" \
       | grep -A3 "put_dec_width((uint64_t)m->chipset\.${F}, 0)" \
       | grep -q "m->chipset\.${F} == 0xFFFFu"; then
        echo "  [PASS] ${F} carries its own == 0xFFFFu ceiling branch"
    else
        echo "  [FAIL] ${F} has no ceiling branch - a saturated 65535 would print bare, which is the defect R0469 removes"
        FAIL=1
    fi
done
N_PLUS=$(printf '%s\n' "${CODE}" | grep -c 'uart0_puts("+")' || true)
if [ "${N_PLUS}" -eq 2 ]; then
    echo "  [PASS] both ceiling branches print the \"+\" marker"
else
    echo "  [FAIL] guest.c prints the \"+\" ceiling marker ${N_PLUS} time(s), want exactly 2"
    FAIL=1
fi

# (4) placement: after max_step_cck, before the on_status callback.
L_STEP=$(printf '%s\n' "${CODE}" | grep -n 'put_dec_width(max_step_cck, 0)' | head -1 | cut -d: -f1)
L_OVER=$(printf '%s\n' "${CODE}" | grep -n 'uart0_puts(" dsk_overflows=")' | head -1 | cut -d: -f1)
L_UNDER=$(printf '%s\n' "${CODE}" | grep -n 'uart0_puts(" dsk_underruns=")' | head -1 | cut -d: -f1)
L_CB=$(printf '%s\n' "${CODE}" | grep -n 'on_status(ctx,' | head -1 | cut -d: -f1)
if [ -n "${L_STEP}" ] && [ -n "${L_OVER}" ] && [ -n "${L_UNDER}" ] && [ -n "${L_CB}" ] \
   && [ "${L_STEP}" -lt "${L_OVER}" ] && [ "${L_OVER}" -lt "${L_UNDER}" ] \
   && [ "${L_UNDER}" -lt "${L_CB}" ]; then
    echo "  [PASS] both fields sit after max_step_cck and before the on_status callback"
else
    echo "  [FAIL] placement wrong (max_step_cck='${L_STEP}' overflows='${L_OVER}' underruns='${L_UNDER}' on_status='${L_CB}') - they belong with the chipset fields, inside the same line (ADR-0059 D3)"
    FAIL=1
fi

# (5) one spelling: nothing else prints these field names.
for F in dsk_overflows dsk_underruns; do
    OTHERS=$(cd "${ROOT}" && grep -rl "uart0_puts(\" ${F}=\")" --include='*.c' src 2>/dev/null \
             | grep -v '^src/hal/rpi4/guest\.c$' || true)
    if [ -z "${OTHERS}" ]; then
        echo "  [PASS] ${F} is printed by guest.c alone"
    else
        echo "  [FAIL] ${F} is also printed by:${OTHERS} - one spelling (ADR-0037 D3)"
        FAIL=1
    fi
done

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the disk FIFO disclosures are printed, with their ceiling rendered"
fi
exit "${FAIL}"
