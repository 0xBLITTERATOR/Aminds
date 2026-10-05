#!/usr/bin/env bash
#
# R0524 (ADR-0068 Amendment A1 D4, specs/input_halves.md Sec 6) - THE
# OBSERVATION CHECK AND THE TWO AMENDED ASSERTIONS, PROVED BY MUTATION on a
# scratch tree.
#
#   M01-M59 less M22 (58 mutants; M22 retired by ADR-0066 A1, R0526: its premise,
#            the exception F4, no longer exists)  mutants of
#            tests/check_component_observation.sh: each must make it
#            FAIL, with the targeted check's number among the failing lines;
#   Q1-Q17   mutants of the two amended assertions, tests/check_input_boundary.sh
#            (4) and tests/check_board_hash.sh (5): each must fail the named check;
#   N1-N4    negative controls: the real tree passes the three scripts, the
#            unmutated scratch copy passes, comment-only mentions and an
#            exempt wiring access pass.
#
# Every mutant must be KILLED; the unmutated copy must pass FIRST; an edit whose
# anchor is not found (or not unique) is an ERROR of the runner, never a pass.
# The repository is never modified: src/hal, src/machine, include/aminds,
# tools/refexport and the three scripts are copied into a temporary directory,
# one mutation at a time, and the copy is deleted on exit (precedent:
# releases/R0451_IACK_ESYNC/tests/host/mutate_bus_discipline.sh).
#
# Usage:  bash mutate_component_observation.sh <repo-root>
# Exit 0 iff every control and every mutant behaved as required.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0524_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
HEAD_PORT="${ROOT}/releases/R0524_Input_Host_Halves/tests/host/ref/am_input_port_head.c"
BAD=0
KILLED=0; TOTAL=0
QKILLED=0; QTOTAL=0

PORT="src/hal/am_input_port.c"
HDR="include/aminds/am_input_port.h"
BR="src/hal/am_input_bridge.c"
DRV="src/hal/rpi4/kbd_input.c"
RX="tools/refexport/refexport.c"
DEN="src/machine/am_denise.c"
PAU="src/machine/am_paula.c"
MAIN="src/hal/rpi4/main.c"
CO="tests/check_component_observation.sh"
IB="tests/check_input_boundary.sh"
BHS="tests/check_board_hash.sh"

fresh() {
    rm -rf "${T}"
    mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"
    cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"
    cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/${CO}" "${ROOT}/${IB}" "${ROOT}/${BHS}" "${T}/tests/"
}
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }

# edit <file> <old> <new> [count]: a literal replacement; <old> must occur exactly <count> times (default 1)
edit() {
    OLD="$2" NEW="$3" CNT="${4:-1}" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; $want = $ENV{CNT}; }
        $c = () = /\Q$o\E/g;
        die "anchor found $c time(s), want $want: $o\n" if $c != $want;
        s/\Q$o\E/$n/g;' "${T}/$1" || die "an anchor did not match in $1"
}
# inject <file> <function> <statement>: the statement becomes the first statement of the function's body
inject() {
    FN="$2" STMT="$3" perl -0777 -i -pe '
        BEGIN { $f = $ENV{FN}; $s = $ENV{STMT}; }
        $c = () = /^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{/mg;
        die "function $f found $c time(s), want 1\n" if $c != 1;
        s/(^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{)/$1\n    $s/m;' "${T}/$1" || die "function $2 not found in $1"
}
# append <file> <text>
append() { printf '\n%s\n' "$2" >> "${T}/$1"; }
# after_first_include <file> <text>: the text on its own line after the file's first #include line
after_first_include() {
    TXT="$2" perl -0777 -i -pe 'BEGIN { $t = $ENV{TXT}; } $c = s/(^[ \t]*#[ \t]*include[^\n]*\n)/$1$t\n/m; die "no #include\n" unless $c;' "${T}/$1" || die "no #include in $1"
}
# perl_edit <file> <perl-code operating on $_ and dying when it did not apply>
perl_edit() { perl -0777 -i -pe "$2" "${T}/$1" || die "edit failed in $1"; }

# kill <label> <script> <want-numbers...>: the script must exit non-zero with a [FAIL] (n) for each n
kill_check() {
    local kind="$1" label="$2" script="$3"; shift 3
    local out rc n ok=1 missing=""
    out="$(cd "${T}" && bash "${script}" 2>&1)"; rc=$?
    for n in "$@"; do
        printf '%s\n' "${out}" | grep -qE "^[[:space:]]+\[FAIL\] \(${n}\)" || { ok=0; missing="${missing} (${n})"; }
    done
    if [ "${kind}" = M ]; then TOTAL=$((TOTAL + 1)); else QTOTAL=$((QTOTAL + 1)); fi
    if [ "${rc}" -ne 0 ] && [ "${ok}" -eq 1 ]; then
        if [ "${kind}" = M ]; then KILLED=$((KILLED + 1)); else QKILLED=$((QKILLED + 1)); fi
        echo "  killed   ${label} [${script##*/} $*]"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | cut -c1-210 | sed 's/^/             /'
    else
        BAD=1
        echo "  SURVIVED ${label}: exit ${rc}, failing checks missing:${missing:- none}"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[(FAIL|PASS)\]' | cut -c1-160 | sed 's/^/             /'
    fi
    LAST_OUT="${out}"
}
passes() {   # label script
    local out rc
    out="$(cd "${T}" && bash "$2" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then
        echo "  as required  $1: $2 passes"
    else
        BAD=1; echo "  UNEXPECTED   $1: $2 exit ${rc}"; printf '%s\n' "${out}" | grep -E '\[FAIL\]' | cut -c1-200 | sed 's/^/             /'
    fi
}
M() { kill_check M "$1" "${CO}" "${@:2}"; }

echo "=== R0524: the observation check and the two amended assertions, by mutation ==="
echo "--- negative controls"
# N1: the real tree
for s in "${CO}" "${IB}" "${BHS}"; do
    out="$(bash "${ROOT}/${s}" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  N1: the real tree passes ${s}"; else BAD=1; echo "  UNEXPECTED   N1: the real tree fails ${s}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-200; fi
done
# N2: the unmutated scratch copy
fresh
for s in "${CO}" "${IB}" "${BHS}"; do passes "N2: the unmutated scratch copy" "${s}"; done
# N3: comment-only mentions
fresh
inject "${PORT}" port_closed '/* am_machine_t */'
inject "${PORT}" am_input_port_boundary '/* port->count */'
inject "${BR}" held_is '/* am_machine_t */'
inject "${PORT}" port_take '/* port->kbd, am_kbd_post_event( */'
passes "N3: comment-only mentions (am_machine_t in a host function and in the bridge, port->count in the boundary)" "${CO}"
# N4: the one-line bit_* definitions end on their own line; a wiring function may name a machine member; a comment-only R8 text
fresh
inject "${PORT}" am_input_port_init '(void)port->kbd;'
inject "${MAIN}" ks_drain '/* kbd_input_port()->count = 0u; */'
passes "N4: a wiring function naming a machine-owned member, and kbd_input_port()->count in a comment of main.c (bit_get/bit_set/bit_clr read as host functions that name no machine member)" "${CO}"

echo "--- M01-M59 less M22 (retired by R0526): mutants of check_component_observation.sh"
fresh; inject "${PORT}" port_closed 'am_machine_t *r0524_m = 0; (void)r0524_m;'; M "M01 (2) R1: port_closed names am_machine_t" 2
fresh; append "${BR}" 'static void r0524_f(void) { am_machine_t *r0524_x = 0; (void)r0524_x; }'; M "M02 (4) R1: the bridge gains a function naming am_machine_t" 4
fresh; inject "${DRV}" sink_event '(void)g_machine.timing;'; M "M03 (5) R1: sink_event reads g_machine.timing" 5
fresh; inject "${RX}" rx_parse_event '(void)sizeof(am_machine_t);'; M "M04 (6) R1: rx_parse_event names am_machine_t" 6
fresh; edit "${PORT}" 'return port->recovering || port->count >= AM_INPUT_PORT_CAP;' 'return port->recovering || port->count >= AM_INPUT_PORT_CAP || machine->timing.cck;'; M "M05 (2) R2: port_closed reads machine->timing.cck" 2
fresh; inject "${BR}" held_is '(void)r0524_m->x;'; M "M06 (4) R2: a bridge function dereferences m->" 4
fresh; inject "${DRV}" kbd_input_poll '(void)g_bridge.held;'; M "M07 (5) R2: kbd_input_poll reads g_bridge.held" 5
fresh; after_first_include "${PORT}" 'static int r0524_state;'; M "M08 (2) R3: a file-scope static int in am_input_port.c" 2
fresh; after_first_include "${BR}" 'static int r0524_state;'; M "M09 (4) R3: the same in the bridge" 4
fresh; edit "${DRV}" 'static am_disk_select_t      g_disk_select;' 'static am_disk_select_t      g_disk_select;
static int                   r0524_fourth;'; M "M10 (5) R3: a fourth file-scope object in kbd_input.c" 5
fresh; inject "${PORT}" am_input_port_boundary '(void)port->count;'; M "M11 (3) R4d: the boundary reads port->count" 3
fresh; inject "${PORT}" am_input_port_boundary 'port->down[0] = 0u;'; M "M12 (3) R4d: the boundary writes port->down" 3
fresh; inject "${PORT}" am_input_port_push_key '(void)port->observer;'; M "M13 (2) R4d: a push reads port->observer" 2
fresh; inject "${PORT}" port_take '(void)port->kbd;'; M "M14 (2) R4d: port_take reads port->kbd" 2
fresh; edit "${HDR}" '} am_input_port_t;' '    uint32_t r0524_extra;
} am_input_port_t;'; M "M15 (1) R4a: a member without a tag" 1
fresh; append "${PORT}" 'static void r0524_extra(void) {}'; M "M16 (2) R4b: a function in no group" 2
fresh; inject "${PORT}" am_input_port_boundary '(void)am_input_port_push_key(port, (am_kbd_event_t){0});'; M "M17 (3) R4d: the boundary calls a host function other than the hand-off" 3
fresh; inject "${PORT}" port_take 'port_key(port, *out);'; M "M18 (2) R4d: port_take calls port_key" 2
fresh; inject "${PORT}" am_input_port_boundary 'am_input_port_t *r0524_alias = port;'; M "M19 (3) R4c: the boundary declares an alias" 3
fresh; edit "${HDR}" 'refused;            /* [host] events refused, ever */' 'refused;            /* events refused, ever */'; M "M20 (1) R4a: the [host] tag removed from refused" 1
fresh; edit "${HDR}" 'refused;            /* [host] events refused, ever */' 'refused;            /* [both] events refused, ever */'; M "M21 (1) R4a: refused carries [both]" 1
# M22 retired by ADR-0066 A1 (R0526): the exception F4 no longer exists; the stale-exception rule R5 is exercised for E-PROF by M43
fresh; after_first_include "${DEN}" 'static int r0524_second;'; M "M23 (7) R3/R5: a third file-scope object in am_denise.c" 7
fresh; : > "${T}/${PORT}"; M "M24 (2) instrument: am_input_port.c emptied (the stripper must fail, not pass)" 2
fresh; perl_edit "${HDR}" 's/\[(?:host|machine)\] ?//g or die'; M "M25 (1) instrument: every tag removed from the header" 1
fresh; edit "${HDR}" '} am_input_port_t;' '} am_input_port_r0524_t;'; M "M26 (1) instrument: the struct's typedef renamed" 1
fresh; cp "${HEAD_PORT}" "${T}/${PORT}"; M "M27 (2)/(3) R4d: the split reverted (HEAD's am_input_port.c)" 3
for m in reset_pending count head q dev_pending down recovering; do
    printf '%s\n' "${LAST_OUT}" | grep -qE "am_input_port_boundary\.${m}\b" || { BAD=1; echo "  UNEXPECTED   M27: the pair (am_input_port_boundary, ${m}) is not reported"; }
done
printf '%s\n' "${LAST_OUT}" | grep -E "R4d: machine functions naming host-owned members" | cut -c1-260 | sed 's/^/             M27 pairs: /'
fresh; append "${PAU}" 'static void r0524_f(void) { am_chipset_t *r0524_x = 0; (void)r0524_x; }'; M "M28 (8) R1: am_paula.c gains am_chipset_t (the allowance is one identifier)" 8
fresh; inject "${PORT}" am_input_port_push_key '(void)am_kbd_post_event((am_kbd_model_t *)0, ev);'; M "M29 (2) R1 host extra: a push calls am_kbd_post_event" 2
fresh; inject "${PORT}" am_input_port_push_key 'struct r0524_s *r0524_p = 0; r0524_p->record(0, 0);'; M "M30 (2) R1 host extra: a push calls a callback on a local pointer" 2
fresh; inject "${DRV}" sink_event '(void)g_port.head;'; M "M31 (5) R4d: sink_event names g_port.head" 5
fresh; inject "${DRV}" observe_key '(void)g_port.count;'; M "M32 (5) R4d: observe_key names g_port.count" 5
fresh; append "${DRV}" 'static void r0524_extra(void) {}'; M "M33 (5) R4b: a function in no group in kbd_input.c" 5
fresh; perl_edit "${DRV}" 's/\bobserve_key\b/r0524_observe_key/g or die'; M "M34 (5) R4b: observe_key renamed: a listed function that does not exist" 5
fresh; inject "${RX}" rx_parse_event '(void)r0524_s->x;'; M "M35 (6) R2: rx_parse_event gains a receiver other than ev" 6
fresh; inject "${DEN}" den_load_words '(void)sizeof(am_chipset_t);'; M "M36 (7) R1: a Denise function names am_chipset_t" 7
fresh; inject "${DEN}" den_load_words '(void)r0524_z->x;'; M "M37 (7) R2: a Denise function gains a receiver" 7
fresh; inject "${PAU}" pa_filter_zero '(void)r0524_z->x;'; M "M38 (8) R2: a Paula function gains a receiver" 8
fresh; edit "${PAU}" 'static const int32_t k_aud_flt_op' 'static int32_t k_aud_flt_op'; M "M39 (8) R3: const removed from k_aud_flt_op" 8
fresh; perl_edit "${PORT}" 's/\bbit_clr\b/r0524_bit_clr/g or die'; M "M40 (2) R4b: bit_clr renamed: a listed function that does not exist" 2
fresh; inject "${PORT}" am_input_port_push_key 'am_input_port_t *r0524_alias2 = port;'; M "M41 (2) R4c: a push declares an alias" 2
fresh; inject "${DEN}" den_load_words '(void)am_engine_prof_active;'; M "M42 (7) R6: a Denise function names am_engine_prof_active" 7
fresh; perl_edit "${DEN}" 's/^[ \t]*am_engine_prof_quiet_clocks \+= [^\n]*;\n//m or die'; M "M43 (7) R5/R6: the am_engine_prof_quiet_clocks statement deleted: E-PROF stale" 7
fresh; inject "${DEN}" den_load_words 'AM_ENGINE_PROF_BEGIN(DEN, 0u)'; M "M44 (7) R6: a ninth AM_ENGINE_PROF macro use" 7
fresh; inject "${PORT}" port_closed '(void)am_engine_prof_calls;'; M "M45 (2) R6: port_closed names am_engine_prof_calls" 2
fresh; inject "${BR}" held_is '(void)am_engine_prof_cycles;'; M "M46 (4) R6: a bridge function names am_engine_prof_cycles" 4
fresh; inject "${DRV}" sink_event 'extern int r0524_ext;'; M "M47 (5) R6: sink_event declares an extern object" 5
fresh; inject "${PAU}" pa_filter_zero '(void)am_engine_prof_active;'; M "M48 (8) R6: a Paula function names am_engine_prof_active" 8
fresh; edit "${HDR}" '#endif /* AMINDS_AM_INPUT_PORT_H */' 'extern uint32_t r0524_g;
#endif /* AMINDS_AM_INPUT_PORT_H */'; inject "${PORT}" port_closed '(void)r0524_g;'; M "M49 (2) R6: G is derived from the headers: a new extern object named by port_closed" 2
fresh; inject "${PORT}" port_closed 'static uint32_t r0524_n;'; M "M50 (2) R7: a function-local static in port_closed" 2
fresh; inject "${DEN}" den_load_words 'static uint32_t r0524_n;'; M "M51 (7) R7: the same in a Denise function" 7
fresh; inject "${PAU}" pa_filter_zero 'static uint32_t r0524_n;'; M "M52 (8) R7: the same in a Paula function" 8
fresh; inject "${DRV}" sink_event 'static uint32_t r0524_n;'; M "M53 (5) R7: the same in sink_event" 5
fresh; inject "${MAIN}" ks_drain 'kbd_input_port()->count = 0u;'; M "M54 (9) R8: main.c writes kbd_input_port()->count" 9
fresh; inject "${MAIN}" ks_drain 'am_input_port_t *r0524_p = kbd_input_port();'; M "M55 (9) R8: main.c aliases kbd_input_port()" 9
fresh; inject "${RX}" rx_num '(void)kbd_input_port();'; M "M56 (9) R8: tools/refexport/refexport.c uses kbd_input_port()" 9
fresh; edit "${MAIN}" 'put_dec((uint64_t)kbd_input_port()->refused);' 'put_dec((uint64_t)0);'; M "M57 (9) R5: the ->refused read replaced by 0: E-REFUSED stale" 9
fresh; inject "${MAIN}" ks_drain '(void)am_input_port_boundary(kbd_input_port(), &g_machine, 0, 0u);'; M "M58 (9) R8: a third boundary call (the listed count is exact)" 9
fresh; edit "${HDR}" 'refused;            /* [host] events refused, ever */' 'refused;            /* [machine] events refused, ever */'; M "M59 (1) R4a: refused's tag moved to [machine] (the tagged sets differ from the pinned sets)" 1

echo "--- Q1-Q17: mutants of the two amended assertions"
Q() { kill_check Q "$1" "$2" "${@:3}"; }
# Q1: the take loop before the tick and the hook
fresh
perl_edit "${PORT}" 'my $blk; s/(    \/\* 2\.-3\..*?\n    \}\n)\n?/$blk = $1; ""/se or die "no block"; s/(    \/\* 1\. on the boundary)/$blk\n$1/ or die "no step 1";'
Q "Q1 (4a): the take loop before the tick and the hook" "${IB}" 4
# Q2: /KBRST before the take loop (the loop after the /KBRST block)
fresh
perl_edit "${PORT}" 'my $blk; s/(    \/\* 2\.-3\..*?\n    \}\n)\n?/$blk = $1; ""/se or die "no block"; s/(\n    return AM_OK;\n\}\s*$)/\n$blk$1/ or die "no tail";'
Q "Q2 (4a): /KBRST before the take loop" "${IB}" 4
# Q3: a second take loop after /KBRST
fresh; edit "${PORT}" '    return AM_OK;
}' '    {
        port_cursor_t r0524_c2;
        am_input_ev_t r0524_e2;
        memset(&r0524_c2, 0, sizeof r0524_c2);
        while (port_take(port, &r0524_c2, &r0524_e2)) {
        }
    }
    return AM_OK;
}' ; Q "Q3 (4a): a second while (port_take(...)) loop after /KBRST" "${IB}" 4
fresh; edit "${PORT}" '            port->head = (port->head + 1u) % AM_INPUT_PORT_CAP;
' '' ; Q "Q4 (4b): the head advance deleted from the queue stage" "${IB}" 4
fresh; perl_edit "${PORT}" 's/        port->recovering = 0u;\n(        cur->stage = TAKE_DOWN;)/$1/ or die; s/(        cur->stage = TAKE_BTN;\n)/$1        port->recovering = 0u;\n/ or die'
Q "Q5 (4b): port->recovering = 0u moved after the BREAK scan" "${IB}" 4
fresh; edit "${PORT}" 'out->u.ptr.kind = AM_PTR_EV_BTN;' 'out->u.ptr.kind = AM_PTR_EV_R0524_TMP;'; edit "${PORT}" 'out->u.ptr.kind = AM_PTR_EV_DEV_STATUS;' 'out->u.ptr.kind = AM_PTR_EV_BTN;'; edit "${PORT}" 'out->u.ptr.kind = AM_PTR_EV_R0524_TMP;' 'out->u.ptr.kind = AM_PTR_EV_DEV_STATUS;'
Q "Q6 (4b): the BTN stage and the DEV stage exchanged" "${IB}" 4
fresh; edit "${PORT}" 'port->dev_pending[d] = 0u;' 'port->r0524_tmp = 0u;'; edit "${PORT}" 'port->reset_pending = 0u;' 'port->dev_pending[d] = 0u;'; edit "${PORT}" 'port->r0524_tmp = 0u;' 'port->reset_pending = 0u;'
Q "Q7 (4b): the RESET stage before the DEV stage (their clears exchanged)" "${IB}" 4
fresh; edit "${PORT}" 'uint8_t code = cur->code++;' 'uint8_t code = (uint8_t)(127u - cur->code++);'; Q "Q8 (4b): the BREAK scan descending" "${IB}" 4
fresh; edit "${PORT}" 'if (!port->recovering) {' 'if (0) {'; Q "Q9 (4b): the if (!port->recovering) test deleted (the recovery always runs)" "${IB}" 4
fresh; edit "${PORT}" 'case AM_INPUT_EV_RESET:    port_reset(port); break;' 'case AM_INPUT_EV_RESET:    am_kbd_post_reset(port->kbd); break;'; Q "Q10 (5): the dispatch's RESET case calls am_kbd_post_reset directly" "${BHS}" 5
fresh; edit "${PORT}" 'out->kind = (uint8_t)AM_INPUT_EV_RESET;' 'out->kind = (uint8_t)AM_INPUT_EV_KEY;'; Q "Q11 (5): port_take's recovery stages no longer yield AM_INPUT_EV_RESET" "${BHS}" 5
fresh; inject "${PORT}" port_take 'port_record(port, AM_INREC_OTHER, 0u, 0u, 1);'; Q "Q12 (5): port_take calls port_record" "${BHS}" 5
fresh; edit "${PORT}" 'case AM_INPUT_EV_POINTING: port_pointing(port, e.u.ptr.kind, e.u.ptr.arg); break;
' ''; Q "Q13 (5): the dispatch's POINTING case deleted" "${BHS}" 5
fresh; edit "${PORT}" 'am_pointing_model_field(port->ptr);' 'am_pointing_model_field(port->ptr);
            port_record(port, AM_INREC_OTHER, 0u, 0u, 1);'; Q "Q14 (5) [R0522 5a]: the pointing hook recorded" "${BHS}" 5
fresh; edit "${PORT}" '        am_kbd_post_reset(port->kbd);
        port_record(port, AM_INREC_KEY_RESET, 0u, 0u, 1);' '        port_record(port, AM_INREC_KEY_RESET, 0u, 0u, 1);
        am_kbd_post_reset(port->kbd);'; Q "Q15 (5) [R0522 5b]: the reset recorded before its call" "${BHS}" 5
fresh; perl_edit "${PORT}" 's/        port_record\(port, kind == AM_PTR_EV_DX.*?\(uint32_t\)kind, arg, ok\);\n//s or die'; Q "Q16 (5) [R0522 5c]: the pointing call not recorded" "${BHS}" 5
fresh; edit "${PORT}" 'am_kbd_model_reset(port->kbd);' 'am_kbd_model_reset(port->kbd);
        port_record(port, AM_INREC_OTHER, 0u, 0u, 1);'; Q "Q17 (5) [R0522 5d]: the model reset recorded" "${BHS}" 5

echo
echo "check_component_observation.sh: ${KILLED} of ${TOTAL} mutants killed; the two amended assertions: ${QKILLED} of ${QTOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 58 ] && [ "${QTOTAL}" -eq 17 ]; then
    echo "ALL KILLED (58 + 17 = 75), every control as required"
    exit 0
fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 58 + 17)"
exit 1
