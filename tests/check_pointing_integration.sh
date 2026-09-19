#!/usr/bin/env bash
#
# check_pointing_integration.sh
#
# R0471 (specs/mouse_delivery_path.md, criterion B11) - THE POINTING
# DEVICE'S LAST WIRE.
#
# WHY A SOURCE-LEVEL GUARD, AND WHY ONLY FOR THIS PART. Unlike R0470, most
# of this release IS host-testable: am_pointing_model.c lives in
# src/machine/ and links into aminds_machine, so test_pointing_model
# executes the model end to end. What no host test can reach is the WIRING
# - main.c and kbd_input.c compile in the cross target only
# (src/hal/rpi4/CMakeLists.txt). This guard covers exactly that gap and
# nothing else; a guard that duplicates a host test is a guard nobody
# maintains.
#
# WHAT IT IS GUARDING AGAINST. Before this release the mouse reached
# nothing, and the failure mode to fear is not a wrong value - it is a call
# quietly absent, which is precisely what R0470 found when am_kbd_bind
# turned out to be called from nowhere in src/ and a keystroke stopped one
# call short of the machine for three releases.
#
#   (1) ks_on_start installs the pointing model: init, then bind to the
#       CHIPSET with the two declared port constants, then
#       kbd_input_bind_pointing - AFTER kbd_input_init, so ADR-0034 D9's
#       normative keyboard triple stays adjacent and check_input_integration
#       .sh clause 1 keeps passing.
#   (2) ks_field calls am_pointing_model_field LAST, after the governor,
#       the poll and the keyboard tick.
#   (3) the driver binds the third sink at construction: kbd_input.c passes
#       sink_pointing to am_input_bridge_init, rather than leaving it to a
#       later call that an image could silently omit.
#   (4) the ports are the two NAMED constants, never bare 0 and 1 - the
#       convention is Francesco's to change, and it must be changeable in
#       one place.
#
# ALL CHECKS ARE COMMENT-BLIND: this file's own prose, and main.c's, name
# every symbol below, and a guard that counts prose is a guard that passes
# for the wrong reason.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MAIN="${ROOT}/src/hal/rpi4/main.c"
DRV="${ROOT}/src/hal/rpi4/kbd_input.c"
FAIL=0

echo "=== Checking the pointing device reaches the machine (R0471, B11) ==="

for F in "${MAIN}" "${DRV}"; do
    if [ ! -f "${F}" ]; then
        echo "  [FAIL] ${F} not found"
        exit 1
    fi
done

strip_comments() {
    sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{}gs'
}

MAINC=$(strip_comments "${MAIN}")
DRVC=$(strip_comments "${DRV}")

# A stripper that produces nothing means the check would pass on no text at
# all - R0387's rule: fail loudly instead.
if [ -z "$(printf '%s' "${MAINC}" | tr -d '[:space:]')" ] \
   || [ -z "$(printf '%s' "${DRVC}" | tr -d '[:space:]')" ]; then
    echo "  [FAIL] the comment stripper produced nothing - refusing to pass on unstripped or missing text"
    exit 1
fi

# --- (1) the install, and its position ---------------------------------------
KSSTART=$(printf '%s\n' "${MAINC}" | awk '/^static void ks_on_start/,/^}/')
L_KBD=$(printf '%s\n' "${KSSTART}"  | grep -n 'kbd_input_init(&g_kbd_model)'    | head -1 | cut -d: -f1)
L_PI=$(printf  '%s\n' "${KSSTART}"  | grep -n 'am_pointing_model_init(&g_pointing_model)' | head -1 | cut -d: -f1)
L_PB=$(printf  '%s\n' "${KSSTART}"  | grep -n 'am_pointing_bind(&g_pointing_model'        | head -1 | cut -d: -f1)
L_PS=$(printf  '%s\n' "${KSSTART}"  | grep -n 'kbd_input_bind_pointing(&g_pointing_model)' | head -1 | cut -d: -f1)

if [ -z "${L_PI}" ] || [ -z "${L_PB}" ] || [ -z "${L_PS}" ] || [ -z "${L_KBD}" ]; then
    echo "  [FAIL] ks_on_start does not install the pointing model (kbd_input_init='${L_KBD}' init='${L_PI}' bind='${L_PB}' sink='${L_PS}') - without all three the mouse reaches nothing, exactly as the keyboard did before R0470"
    FAIL=1
elif [ "${L_KBD}" -lt "${L_PI}" ] && [ "${L_PI}" -lt "${L_PB}" ] && [ "${L_PB}" -lt "${L_PS}" ]; then
    echo "  [PASS] ks_on_start: after kbd_input_init, then pointing init, bind, sink"
else
    echo "  [FAIL] wrong order in ks_on_start (kbd_input_init='${L_KBD}' init='${L_PI}' bind='${L_PB}' sink='${L_PS}') - the pointing install must follow the keyboard triple, which ADR-0034 D9 keeps adjacent"
    FAIL=1
fi

# --- (2) the binding is to the chipset, with the two named constants ---------
if printf '%s\n' "${KSSTART}" | tr -d ' \n' | grep -q 'am_pointing_bind(&g_pointing_model,&g_machine.chipset,AM_PTR_PORT,AM_SW_PORT)'; then
    echo "  [PASS] it binds to g_machine.chipset with AM_PTR_PORT and AM_SW_PORT"
else
    echo "  [FAIL] the bind does not pass &g_machine.chipset with the two NAMED port constants - a bare 0 and 1 would bury a convention that is Francesco's to change in a call site"
    FAIL=1
fi

# --- (3) ks_field presents LAST ----------------------------------------------
KSFIELD=$(printf '%s\n' "${MAINC}" | awk '/^static void ks_field/,/^}/')
L_TICK=$(printf '%s\n' "${KSFIELD}" | grep -n 'am_kbd_model_tick(&g_kbd_model, AM_KS_FIELD_US)' | head -1 | cut -d: -f1)
L_FLD=$(printf  '%s\n' "${KSFIELD}" | grep -n 'am_pointing_model_field(&g_pointing_model)'      | head -1 | cut -d: -f1)
if [ -n "${L_TICK}" ] && [ -n "${L_FLD}" ] && [ "${L_TICK}" -lt "${L_FLD}" ]; then
    echo "  [PASS] ks_field presents the pointing state last, after the keyboard tick"
else
    echo "  [FAIL] am_pointing_model_field is missing from ks_field or does not come last (tick='${L_TICK}' field='${L_FLD}') - it must run after the poll that may have delivered its packets in this very field"
    FAIL=1
fi

# --- (4) the third sink is bound AT CONSTRUCTION -----------------------------
if printf '%s\n' "${DRVC}" | tr -d ' \n' | grep -q 'am_input_bridge_init(&g_bridge,sink_event,sink_reset,sink_pointing,'; then
    echo "  [PASS] kbd_input.c passes sink_pointing to am_input_bridge_init"
else
    echo "  [FAIL] the third sink is not passed at bridge construction - a later bind call is a sink an image can silently omit, which is the R0470 failure mode (kbd_input_init was dead code in every shipped image)"
    FAIL=1
fi

if printf '%s\n' "${DRVC}" | grep -q 'am_pointing_post(g_pointing, ev)'; then
    echo "  [PASS] and the sink posts into the model, never into a chipset seam"
else
    echo "  [FAIL] sink_pointing does not post into the pointing model - ADR-0034 D2: no physical input driver directly changes CIA state"
    FAIL=1
fi

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the pointing device is installed, bound, sunk and presented"
fi
exit "${FAIL}"
