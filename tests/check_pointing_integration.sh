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
#       R0520 (ADR-0068 D3, D8, ratified 2026-10-03; amended where the
#       assertion lives): the hook moved into am_input_port_boundary, after
#       the keyboard tick and BEFORE the queued events (Manifest v2.1
#       Sec 17.3's order - a pointer event popped at a field-closing boundary
#       reaches the next field's hook); ks_field calls that boundary with
#       field_closed = 1. And the third sink PUSHES to the port; the port's
#       boundary posts (check_input_boundary.sh checks (1), (2)).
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
PORT="${ROOT}/src/hal/am_input_port.c"
if [ ! -f "${PORT}" ]; then
    echo "  [FAIL] ${PORT} not found"
    exit 1
fi
PORTC=$(strip_comments "${PORT}")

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

# --- (3) the hook after the tick, now inside the port (R0520) -----------------
KSFIELD=$(printf '%s\n' "${MAINC}" | awk '/^static void ks_field/,/^}/')
PB=$(printf '%s\n' "${PORTC}" | awk '/^am_status_t am_input_port_boundary\(/,/^}/')
L_TICK=$(printf '%s\n' "${PB}" | grep -n 'am_kbd_model_tick(port->kbd, field_us)' | head -1 | cut -d: -f1)
L_FLD=$(printf  '%s\n' "${PB}" | grep -n 'am_pointing_model_field(port->ptr)'      | head -1 | cut -d: -f1)
L_CALL=$(printf '%s\n' "${KSFIELD}" | grep -c 'am_input_port_boundary(kbd_input_port(), &g_machine, 1, AM_KS_FIELD_US)' || true)
if [ -n "${L_TICK}" ] && [ -n "${L_FLD}" ] && [ "${L_TICK}" -lt "${L_FLD}" ] && [ "${L_CALL}" -eq 1 ]; then
    echo "  [PASS] the port's field-closing boundary presents the pointing state after the keyboard tick, and ks_field calls it (R0520)"
else
    echo "  [FAIL] am_pointing_model_field is missing from am_input_port_boundary or does not follow the tick, or ks_field does not call the field-closing boundary (tick='${L_TICK}' field='${L_FLD}' ks_field calls='${L_CALL}') - Manifest v2.1 Sec 17.3: the keyboard tick, then the pointing hook"
    FAIL=1
fi

# --- (4) the third sink is bound AT CONSTRUCTION -----------------------------
if printf '%s\n' "${DRVC}" | tr -d ' \n' | grep -q 'am_input_bridge_init(&g_bridge,sink_event,sink_reset,sink_pointing,'; then
    echo "  [PASS] kbd_input.c passes sink_pointing to am_input_bridge_init"
else
    echo "  [FAIL] the third sink is not passed at bridge construction - a later bind call is a sink an image can silently omit, which is the R0470 failure mode (kbd_input_init was dead code in every shipped image)"
    FAIL=1
fi

# R0520 (ADR-0068 D4): the sink pushes to the port; the port posts at the boundary
if printf '%s\n' "${DRVC}" | grep -q 'am_input_port_push_pointing(&g_port, ev)' \
   && printf '%s\n' "${PORTC}" | grep -q 'am_pointing_post(port->ptr, ev)'; then
    echo "  [PASS] and the sink pushes to the input port, which posts into the model at the boundary - never into a chipset seam"
else
    echo "  [FAIL] sink_pointing does not push to the input port, or the port does not post into the pointing model - ADR-0034 D2: no physical input driver directly changes CIA state"
    FAIL=1
fi

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the pointing device is installed, bound, sunk and presented"
fi
exit "${FAIL}"
