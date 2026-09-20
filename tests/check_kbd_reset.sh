#!/usr/bin/env bash
#
# check_kbd_reset.sh
#
# R0475 (specs/keyboard_reset_consumer.md, criteria F6-F7) - CTRL-AMIGA-
# AMIGA REACHES THE MACHINE, AND THE LOOP SURVIVES THE REWIND.
#
# WHY A SOURCE-LEVEL GUARD. main.c and guest.c compile in the CROSS target
# only, so no host test can execute either. The model-side handshake IS
# host-tested (test_kbd_cia_integration, R0475 group) - what needs a guard
# is the wiring between them.
#
# WHAT IT GUARDS AGAINST.
#   (1) ks_field consumes the line, in the normative order: the MACHINE
#       takes the reset first, the MODEL second. Reversed, the model
#       re-arms and clocks power-up bits into a CIA that is about to be
#       cleared. And the second call is not optional: am_kbd_model_reset
#       is the only thing that clears reset_asserted, so without it the
#       machine resets on EVERY FIELD, for ever.
#   (2) the consumer sits AFTER the keyboard tick - a reset acts on the
#       field just accounted for, not in the middle of accounting.
#   (3) guest.c re-baselines when machine time rewinds. Unfixed,
#       `m->timing.cck - mark_cck` is an UNSIGNED subtraction that
#       underflows to about 2^64 and becomes the numerator of the
#       `ratio=` the status line prints - the line would not fall
#       silent, it would LIE, and a sitting reads ratio first.
#
# COMMENTS ARE STRIPPED before every code check: this file's prose and
# the drivers' own name every symbol below.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MAIN="${ROOT}/src/hal/rpi4/main.c"
GUEST="${ROOT}/src/hal/rpi4/guest.c"
FAIL=0

echo "=== Checking Ctrl-Amiga-Amiga reaches the machine (R0475, F6-F7) ==="

for f in "${MAIN}" "${GUEST}"; do
    [ -f "$f" ] || { echo "  [FAIL] $f not found"; exit 1; }
done
strip() { sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{}gs'; }
MC=$(strip "${MAIN}")
GC=$(strip "${GUEST}")
if [ -z "$(printf '%s' "${MC}${GC}" | tr -d '[:space:]')" ]; then
    echo "  [FAIL] the comment stripper produced nothing - refusing to pass on missing text"
    exit 1
fi

# --- (1)+(2) the consumer, its order, and its position ------------------
KF=$(printf '%s\n' "${MC}" | awk '/^static void ks_field\(void \*ctx\)/,/^}/')
L_TICK=$(printf '%s\n' "${KF}" | grep -n 'am_kbd_model_tick(&g_kbd_model' | head -1 | cut -d: -f1)
L_ASK=$(printf  '%s\n' "${KF}" | grep -n 'am_kbd_reset_asserted(&g_kbd_model)' | head -1 | cut -d: -f1)
L_MACH=$(printf '%s\n' "${KF}" | grep -n 'am_machine_reset(&g_machine)' | head -1 | cut -d: -f1)
L_MOD=$(printf  '%s\n' "${KF}" | grep -n 'am_kbd_model_reset(&g_kbd_model)' | head -1 | cut -d: -f1)

if [ -z "${L_ASK}" ] || [ -z "${L_MACH}" ] || [ -z "${L_MOD}" ]; then
    echo "  [FAIL] ks_field does not consume /KBRST (ask='${L_ASK}' machine='${L_MACH}' model='${L_MOD}') - the line would be asserted and read by nobody, which is the gap R-KB3 recorded from the board"
    FAIL=1
else
    if [ "${L_MACH}" -lt "${L_MOD}" ]; then
        echo "  [PASS] the MACHINE takes the reset first, then the model closes the loop"
    else
        echo "  [FAIL] the order is reversed (machine='${L_MACH}' model='${L_MOD}') - re-arming the keyboard first clocks power-up bits into a CIA that is about to be cleared"
        FAIL=1
    fi
    if [ -n "${L_TICK}" ] && [ "${L_TICK}" -lt "${L_ASK}" ]; then
        echo "  [PASS] it is consumed AFTER the keyboard tick, on the field just accounted for"
    else
        echo "  [FAIL] the consumer does not follow am_kbd_model_tick (tick='${L_TICK}' ask='${L_ASK}')"
        FAIL=1
    fi
fi

# --- (3) the rewind guard ----------------------------------------------
if printf '%s\n' "${GC}" | tr -d ' \n' | grep -q 'if(m->timing.cck<mark_cck){mark_cck=m->timing.cck;'; then
    echo "  [PASS] guest.c re-baselines when machine time rewinds"
else
    echo "  [FAIL] guest.c has no rewind guard - after a reset 'm->timing.cck - mark_cck' underflows to about 2^64 and the status line's ratio becomes nonsense"
    FAIL=1
fi
if printf '%s\n' "${GC}" | tr -d ' \n' | grep -q 'mark_cck=m->timing.cck;mark_t=timer_now();last_frame=m->timing.frame;'; then
    echo "  [PASS] and it re-baselines all three: the mark, its host stamp, and the frame"
else
    echo "  [FAIL] the rewind guard does not re-baseline all three of mark_cck, mark_t and last_frame - fixing one and leaving another stale reads as an oversight later"
    FAIL=1
fi

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the reset reaches the machine, and the loop survives the rewind"
fi
exit "${FAIL}"
