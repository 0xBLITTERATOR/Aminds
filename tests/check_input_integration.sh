#!/usr/bin/env bash
#
# check_input_integration.sh
#
# R0470 (specs/input_integration.md §6, criteria C1-C4) - THE KEYSTROKE'S
# LAST WIRE IS STILL CONNECTED.
#
# WHY A SOURCE-LEVEL GUARD. main.c, guest.c and kbd_input.c are compiled in
# the CROSS target only (src/hal/rpi4/CMakeLists.txt); the only file a host
# target takes from that directory is am_storage_rpi4.c. So no host test can
# execute this path, and R0469 proved what happens when a specification
# pretends otherwise: its Gate 1 named a host run that cannot exist and its
# Gate 3 halted. A structural guard is what this repository uses for a
# property no host test can reach.
#
# WHAT IT IS GUARDING AGAINST. Before R0470 no shipped image bound the
# keyboard model to anything - am_kbd_bind was called from nowhere in src/ -
# so a keystroke was decoded, framed, validated, posted into the model, and
# stopped there, one call short of the machine. Every clause below is a way
# that could silently come back.
#
# All four checks are COMMENT-BLIND: six of the eleven textual hits on these
# names in main.c are prose, and a guard that counts prose is a guard that
# passes for the wrong reason.
#
#   (1) ks_on_start binds, in ADR-0034 D9's normative order: init, THEN
#       bind against the shipped CIA-A, then kbd_input_init - and NOTHING
#       between the init and the bind, which is the order whose violation
#       had two Gate 2 repairs verified on a path no caller has.
#   (2) ks_field runs the governor FIRST AND COMPLETE, then polls, then
#       ticks. The governor arms an instrument and measures a deadline
#       (ADR-0056 A3.5); input work must not sit inside that.
#       R0520 (ADR-0068 D5, ratified 2026-10-03; amended where the assertion
#       lives, ADR-0066 R-DN2's rule): the tick now runs inside the input
#       port's field-closing boundary, so the order is the governor, then the
#       poll (decode only), then am_input_port_boundary(..., 1,
#       AM_KS_FIELD_US); the tick's own position inside the port is
#       check_input_boundary.sh check (4).
#   (3) exactly ONE call site passes ks_field, and the other three still
#       pass gov_field_paced - so the Kickstart run gained a keyboard and
#       the R-PO and pacing stages did not change. R0520: the call site's
#       text gains ks_boundary (ADR-0068 D8).
#   (4) AM_KS_FIELD_US is 19967 and its comment DERIVES it from the two
#       ratified timing constants, rather than stating a rounded 20 ms.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="${ROOT}/src/hal/rpi4/main.c"
FAIL=0

echo "=== Checking the keyboard reaches the guest (R0470, C1-C4) ==="

if [ ! -f "${SRC}" ]; then
    echo "  [FAIL] ${SRC} not found"
    exit 1
fi

CODE=$(sed -e 's://.*$::' "${SRC}" | perl -0777 -pe 's{/\*.*?\*/}{}gs')

# --- (1) the binding, and its order -----------------------------------------
KSSTART=$(printf '%s\n' "${CODE}" | awk '/^static void ks_on_start/,/^}/')
L_INIT=$(printf '%s\n' "${KSSTART}" | grep -n 'am_kbd_model_init(&g_kbd_model)' | head -1 | cut -d: -f1)
L_BIND=$(printf '%s\n' "${KSSTART}" | grep -n 'am_kbd_bind(&g_kbd_model, &g_machine\.chipset\.cia_a)' | head -1 | cut -d: -f1)
L_DRV=$(printf '%s\n' "${KSSTART}" | grep -n 'kbd_input_init(&g_kbd_model)' | head -1 | cut -d: -f1)

if [ -z "${L_INIT}" ] || [ -z "${L_BIND}" ] || [ -z "${L_DRV}" ]; then
    echo "  [FAIL] ks_on_start does not init, bind and install the model (init='${L_INIT}' bind='${L_BIND}' driver='${L_DRV}') - without the bind a keystroke stops one call short of the machine"
    FAIL=1
else
    if [ "${L_INIT}" -lt "${L_BIND}" ] && [ "${L_BIND}" -lt "${L_DRV}" ]; then
        echo "  [PASS] ks_on_start: init, then bind to g_machine.chipset.cia_a, then kbd_input_init"
    else
        echo "  [FAIL] wrong order in ks_on_start (init='${L_INIT}' bind='${L_BIND}' driver='${L_DRV}') - ADR-0034 D9 makes init-then-bind normative"
        FAIL=1
    fi
    # Nothing between the init and the bind: the violation ADR-0034 D9 and
    # test_kbd_cia_integration.c both call out by name.
    #
    # Written first as a line-range count over the comment-stripped body,
    # which reported one statement on a tree where the two calls are
    # adjacent: stripping a comment block leaves blank lines, so the
    # arithmetic counted what the stripper left behind. A guard that fails
    # on a healthy tree is a guard that gets relaxed (R0467 Gate 2, C4), so
    # the clause now compares the two statements directly, on the body with
    # blank lines squeezed out.
    BODY=$(printf '%s\n' "${KSSTART}" | grep '[^[:space:]]')
    AFTER_INIT=$(printf '%s\n' "${BODY}" | grep -A1 'am_kbd_model_init(&g_kbd_model)' | tail -1)
    if printf '%s\n' "${AFTER_INIT}" | grep -q 'am_kbd_bind(&g_kbd_model, &g_machine\.chipset\.cia_a)'; then
        echo "  [PASS] nothing sits between the init and the bind"
    else
        echo "  [FAIL] am_kbd_bind does not immediately follow am_kbd_model_init - the statement after the init is: ${AFTER_INIT} - an earlier revision put am_kbd_model_reset there and verified two Gate 2 repairs on a path no caller has"
        FAIL=1
    fi
fi

# --- (2) ks_field's order ---------------------------------------------------
KSFIELD=$(printf '%s\n' "${CODE}" | awk '/^static void ks_field/,/^}/')
# R0528 (ADR-0072 D8, Form H; amended where it lives because a ratified rule changed): the governor's call in ks_field is now
# gov_field_at( (the shared body, taking the log's parity and the driver's clock); it keeps its place first in ks_field, so the clause's
# order test and its message stand. It was gov_field_paced(ctx).
L_GOV=$(printf '%s\n' "${KSFIELD}" | grep -n 'gov_field_at(' | head -1 | cut -d: -f1)
L_POLL=$(printf '%s\n' "${KSFIELD}" | grep -n 'kbd_input_poll()' | head -1 | cut -d: -f1)
# R0520: the tick lives in the port's field-closing boundary (ADR-0068 D5)
L_TICK=$(printf '%s\n' "${KSFIELD}" | grep -n 'am_input_port_boundary(kbd_input_port(), &g_machine, 1, AM_KS_FIELD_US)' | head -1 | cut -d: -f1)
if [ -n "${L_GOV}" ] && [ -n "${L_POLL}" ] && [ -n "${L_TICK}" ] \
   && [ "${L_GOV}" -lt "${L_POLL}" ] && [ "${L_POLL}" -lt "${L_TICK}" ]; then
    echo "  [PASS] ks_field: the governor first and complete, then the poll, then the port's field-closing boundary (the tick, R0520)"
else
    echo "  [FAIL] ks_field's order is wrong or incomplete (gov='${L_GOV}' poll='${L_POLL}' port boundary='${L_TICK}') - the governor arms an instrument and measures a deadline (ADR-0056 A3.5); input work must not sit inside it"
    FAIL=1
fi

# --- (3) exactly one call site moved ----------------------------------------
N_KSF=$(printf '%s\n' "${CODE}" | grep -c 'ks_on_start, ks_field, ks_boundary, ks_on_status' || true)   # R0520: gains ks_boundary
# Counted by subtraction rather than by a line pattern. The first attempt used
# ^[[:space:]]+gov_field_paced,?$ - the name alone on its line - and reported
# two where there are three, because one call site is written
# "gov_field_paced, &g_machine);" with its next argument on the same line. The
# code was right and the clause was wrong, which is the failure mode a guard
# must not have: a guard that fails on a healthy tree gets relaxed (R0467
# Gate 2, C4). So: every occurrence, minus the two that are not argument
# passes - the definition, and ks_field's own call (R0528: now none, N_SELF = 0).
N_ALL=$(printf '%s\n' "${CODE}" | grep -c 'gov_field_paced' || true)
N_DEF=$(printf '%s\n' "${CODE}" | grep -c '^static void gov_field_paced(void \*ctx)' || true)
# R0528 (ADR-0072 D8): ks_field no longer contains gov_field_paced(ctx); (it calls gov_field_at( - clause (2)), so N_SELF is 0 and the subtraction
# still gives the stages' three run calls: gov_field_paced's text remains only in its definition and the three passes. The line is kept
# so that a ks_field that went back to calling it would be counted, not silently ignored.
N_SELF=$(printf '%s\n' "${CODE}" | grep -c '^[[:space:]]*gov_field_paced(ctx);' || true)
N_GOV=$((N_ALL - N_DEF - N_SELF))
if [ "${N_KSF}" -eq 1 ]; then
    echo "  [PASS] exactly one run call passes ks_field (the Kickstart stage)"
else
    echo "  [FAIL] ${N_KSF} run call(s) pass ks_field, want exactly 1"
    FAIL=1
fi
if [ "${N_GOV}" -eq 3 ]; then
    echo "  [PASS] the other three run calls still pass gov_field_paced untouched"
else
    echo "  [FAIL] ${N_GOV} run call(s) pass gov_field_paced, want exactly 3 - the R-PO and pacing stages must be unchanged by this release"
    FAIL=1
fi

# --- (4) the interval is derived, not rounded -------------------------------
if printf '%s\n' "${CODE}" | grep -q '#define AM_KS_FIELD_US 19967u'; then
    echo "  [PASS] AM_KS_FIELD_US is 19967 us"
else
    echo "  [FAIL] AM_KS_FIELD_US is missing or not 19967u - one PAL frame, derived from the timing constants"
    FAIL=1
fi
# The derivation lives in the comment, so this clause reads the RAW file.
if grep -q 'AM_TIMING_CCK_PER_FRAME_PAL / AM_TIMING_CCK_HZ_PAL' "${SRC}"; then
    echo "  [PASS] its comment derives it from AM_TIMING_CCK_PER_FRAME_PAL and AM_TIMING_CCK_HZ_PAL"
else
    echo "  [FAIL] AM_KS_FIELD_US carries no derivation from the two timing constants - a bare 19967 is a magic number (§7.2)"
    FAIL=1
fi

# --- (5) the sitting can diagnose itself ------------------------------------
# R0470 Gate 4, first sitting: it produced no characters and the capture could
# not say why, because the only counters that could have told us are printed by
# the R0422 stage at the end of kernel_main, which a Kickstart run never
# reaches. ks_on_status now prints them. This clause exists so that cannot be
# undone quietly, and so they cannot be re-pointed at the WRONG bridge:
# main.c's own g_kbd_bridge belongs to the R0422 stage and nothing feeds it on
# the Kickstart path, so reading it would give four fields that are zero by
# construction - a diagnostic that cannot diagnose.
KSSTATUS=$(printf '%s\n' "${CODE}" | awk '/^static void ks_on_status/,/^}/')
MISS=""
for F in kbd_present kbd_bad_sync kbd_bad_frame kbd_seq_gaps; do
    printf '%s\n' "${KSSTATUS}" | grep -q "\" ${F}=\"" || MISS="${MISS} ${F}"
done
if [ -z "${MISS}" ]; then
    echo "  [PASS] ks_on_status prints the four keyboard diagnostic fields"
else
    echo "  [FAIL] the Kickstart status line does not print:${MISS} - without them a sitting cannot tell a dead wire from a defect in this release"
    FAIL=1
fi
if printf '%s\n' "${KSSTATUS}" | grep -q 'kbd_input_bridge()'; then
    echo "  [PASS] they are read through kbd_input_bridge(), the bridge the poll feeds"
else
    echo "  [FAIL] ks_on_status does not read kbd_input_bridge() - main.c's own g_kbd_bridge is the R0422 stage's and is fed by nothing here, so those fields would be zero by construction"
    FAIL=1
fi

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the keyboard is bound, polled and ticked, and nothing else moved"
fi
exit "${FAIL}"
