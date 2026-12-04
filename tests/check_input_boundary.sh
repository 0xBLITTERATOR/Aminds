#!/usr/bin/env bash
#
# check_input_boundary.sh
#
# R0520 (ADR-0068 D8, ratified 2026-10-03) - THE HAL-SIDE MODELS ARE ENTERED
# AT THE BOUNDARY, AND ONLY THERE.
#
# WHY A SOURCE-LEVEL GUARD. main.c, guest.c and kbd_input.c compile in the
# CROSS target only; the port itself (src/hal/am_input_port.c) is host-tested
# by R0520's test_input_port, and the machine side by test_hal_boundary. What
# no host test can reach is the board's wiring and the exporter's loop shape.
#
#   (1) in src/hal, the keyboard and pointing models' six machine-entry
#       functions (am_kbd_post_event, am_kbd_post_reset, am_kbd_model_tick,
#       am_kbd_model_reset, am_pointing_post, am_pointing_model_field) and the
#       /KBRST am_machine_reset (the call inside the block conditioned on
#       am_kbd_reset_asserted) appear only in am_input_port.c - plus the named
#       exception, the R0422 bring-up smoke stage's two sinks in main.c
#       (smoke_on_event, smoke_on_reset), whose model is unbound (D3, Reach);
#   (2) the bridge's three sinks in kbd_input.c call only the port's push;
#   (3) the Kickstart loop calls on_boundary and on_field only after
#       am_line_watch_step reports a closed line, and calls
#       am_line_watch_rebase after them; last_frame is gone from it (D5);
#   (4) am_input_port_boundary's order is tick, hook, the take loop - one
#       port_take call, one dispatch for the queue's events and the recovery's
#       alike - then reset (the machine, the callback only on AM_OK, the
#       model) (4a); port_take's stage order is the queue (each element taken
#       and the head advanced before it is yielded), the flag cleared first,
#       the BREAKs ascending, BTN, SW, the DEV_STATUS, the RESET (4b)
#       [R0524, ADR-0068 Amendment A1 amending D8's check (4): the boundary's
#       old pop loop and recovery moved into the host half's one hand-off,
#       port_take];
#   (5) the exporter's new-machine loop calls am_machine_line_barriers after
#       its events block and before am_machine_line_advance, and once after
#       the loop; its am_line_attach precedes its am_machine_reset, and every
#       early return after the attach detaches first (D6);
#   (6) the port's on_machine_reset callback and the observer, as the board
#       installs them, call no am_machine_step, am_machine_line* or model
#       entry point - themselves or one call deep (D3); [R0522, ADR-0070 D3
#       amending ADR-0068 D3 and this check: the hash image's record sink
#       (kbd_input.c, `g_port.record = ...`) is held to the same list and, the
#       sink alone, to no push to the port either (a push from it inside the
#       recovery would change `down` mid-loop); its one-call-deep reach includes
#       the shared record unit, src/hal/am_input_record.c]
#   (7) the Kickstart loop returns 2 on guest_request_halt(), checked after
#       the callbacks, and ks_field requests it when the port's /KBRST reset
#       fails (D3, Decision 1(b)).
#
# COMMENT-BLIND: every check reads comment-stripped text; a stripper that
# produces nothing fails the check (R0387's rule). Mutation-tested at R0520's
# Gate 3 (releases/R0520_HAL_Models_Barrier/docs/gate3_implementation_notes.md);
# check (6)'s R0522 amendment at R0522's Gate 3
# (releases/R0522_Board_Hash/docs/gate3_implementation_notes.md); check (4)'s
# R0524 amendment at R0524's Gate 3 (releases/R0524_Input_Host_Halves/, the
# mutants Q1-Q9 of tests/host/mutate_component_observation.sh). Source-level:
# it reads both branches of AMINDS_BOARD_HASH (#if is not evaluated).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT="${ROOT}/src/hal/am_input_port.c"
MAIN="${ROOT}/src/hal/rpi4/main.c"
GUEST="${ROOT}/src/hal/rpi4/guest.c"
DRV="${ROOT}/src/hal/rpi4/kbd_input.c"
RX="${ROOT}/tools/refexport/refexport.c"
FAIL=0

echo "=== Checking the HAL-side models are entered at the boundary (R0520, ADR-0068 D8) ==="

for f in "${PORT}" "${MAIN}" "${GUEST}" "${DRV}" "${RX}"; do
    [ -f "$f" ] || { echo "  [FAIL] $f not found"; exit 1; }
done
strip() { sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{}gs'; }
PC=$(strip "${PORT}"); MC=$(strip "${MAIN}"); GC=$(strip "${GUEST}"); DC=$(strip "${DRV}"); RC=$(strip "${RX}")
for v in PC MC GC DC RC; do
    if [ -z "$(printf '%s' "${!v}" | tr -d '[:space:]')" ]; then
        echo "  [FAIL] the comment stripper produced nothing ($v) - refusing to pass on missing text"
        exit 1
    fi
done
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
# a function's body, from its definition line to the first column-0 brace
fbody() { printf '%s\n' "$1" | awk -v re="$2" '$0 ~ re {on=1} on {print} on && /^}/ {exit}'; }
# the line number (1-based) of the first match of an ERE in a text
lnum() { printf '%s\n' "$1" | grep -nE -- "$2" | head -1 | cut -d: -f1; }
# the line of the brace that closes the block opened on line $2 of text $1
blockend() { printf '%s\n' "$1" | awk -v s="$2" 'NR >= s { n = gsub(/\{/, "{"); m = gsub(/\}/, "}"); d += n - m; if (NR > s || n > 0) started = 1; if (started && d <= 0) { print NR; exit } }'; }

ENTRY='(^|[^a-zA-Z_])(am_kbd_post_event|am_kbd_post_reset|am_kbd_model_tick|am_kbd_model_reset|am_pointing_post|am_pointing_model_field|am_kbd_reset_asserted)\('
FORBID='(^|[^a-zA-Z_])(am_machine_step|am_machine_line[a-z_]*|am_kbd_post_event|am_kbd_post_reset|am_kbd_model_tick|am_kbd_model_reset|am_pointing_post|am_pointing_model_field)\('

# --- (1) reach ------------------------------------------------------------
bad=""
while IFS= read -r f; do
    [ "$f" = "${PORT}" ] && continue
    t=$(strip "$f")
    if [ "$f" = "${MAIN}" ]; then
        # the named exception: the R0422 smoke stage's two sinks, nothing else
        t=$(printf '%s\n' "$t" | sed -e '/^static void smoke_on_event(/,/^}/d' -e '/^static void smoke_on_reset(/,/^}/d')
    fi
    c=$(printf '%s\n' "$t" | grep -cE "${ENTRY}" || true)
    [ "$c" -ne 0 ] && bad="${bad} ${f#${ROOT}/}(${c})"
done < <(find "${ROOT}/src/hal" -name '*.c' -o -name '*.h' | sort)
smoke=$(printf '%s\n' "${MC}" | sed -n -e '/^static void smoke_on_event(/,/^}/p' -e '/^static void smoke_on_reset(/,/^}/p' | grep -cE "${ENTRY}" || true)
smoke_bad=$(printf '%s\n' "${MC}" | sed -n -e '/^static void smoke_on_event(/,/^}/p' -e '/^static void smoke_on_reset(/,/^}/p' | grep -E "${ENTRY}" | grep -vcE 'am_kbd_post_event\(&g_kbd_model, ev\)|am_kbd_post_reset\(&g_kbd_model\)' || true)
PB=$(fbody "${PC}" '^am_status_t am_input_port_boundary\(')
n_reset=$(printf '%s\n' "${PC}" | grep -cE '(^|[^a-zA-Z_])am_machine_reset\(' || true)
L_ASK=$(lnum "${PB}" 'if \(field_closed && am_kbd_reset_asserted\(port->kbd\)\) \{')
L_MR=$(lnum "${PB}" '(^|[^a-zA-Z_])am_machine_reset\(machine\)')
E_ASK=""; [ -n "${L_ASK}" ] && E_ASK=$(blockend "${PB}" "${L_ASK}")
if [ -z "${bad}" ] && [ "${smoke_bad}" -eq 0 ] && [ "${n_reset}" -eq 1 ] && [ -n "${L_ASK}" ] && [ -n "${L_MR}" ] && [ -n "${E_ASK}" ] \
   && [ "${L_ASK}" -lt "${L_MR}" ] && [ "${L_MR}" -lt "${E_ASK}" ]; then
    pass "(1) in src/hal the six model entry points and the /KBRST am_machine_reset (once, inside the block conditioned on am_kbd_reset_asserted) appear only in am_input_port.c, plus the R0422 smoke stage's two sinks in main.c (${smoke} calls, unbound model)"
else
    fail "(1) model entry points outside the port:${bad:- none}; smoke-stage calls other than its two posts: ${smoke_bad}; am_machine_reset in the port: ${n_reset} (want 1); the conditioned block: ask='${L_ASK}' reset='${L_MR}' block end='${E_ASK}'"
fi

# --- (2) the sinks only push ------------------------------------------------
# [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D2.1 and Amends row 8; spec 3.4 (C-13).] Each event sink calls exactly
# its family's menu filter and its one push on &g_port; sink_reset closes the menu first (am_disk_menu_reset), then pushes; the fourth sink,
# sink_host, calls only the menu's host entry and pushes nothing. The call set is the raw text of each body (the filter call sits inside
# #ifdef AMINDS_DISK_MENU, one definition per sink), in order.
ok2=1; why2=""
for pair in "sink_event:am_disk_menu_filter_key:am_input_port_push_key" "sink_reset:am_disk_menu_reset:am_input_port_push_reset" "sink_pointing:am_disk_menu_filter_pointing:am_input_port_push_pointing" "sink_host:am_disk_menu_host:"; do
    fn=${pair%%:*}; rest=${pair#*:}; filt=${rest%%:*}; want=${rest#*:}
    b=$(fbody "${DC}" "^static void ${fn}\\(")
    calls=$(printf '%s\n' "$b" | sed '1d' | grep -oE '[a-zA-Z_][a-zA-Z0-9_]*[[:space:]]*\(' | sed -E 's/[[:space:]]*\($//' | grep -vxE 'if|while|for|switch|return|sizeof' | tr '\n' ' ')
    if [ -n "${want}" ]; then
        expect="${filt} ${want} "
        arg=$(printf '%s\n' "$b" | grep -cE "${want}\\(&g_port" || true)
    else
        expect="${filt} "
        arg=1
    fi
    farg=$(printf '%s\n' "$b" | grep -cE "${filt}\\(&g_disk_menu, &g_port" || true)
    if [ -z "$b" ] || [ "$calls" != "${expect}" ] || [ "$arg" -ne 1 ] || [ "$farg" -ne 1 ]; then ok2=0; why2="${why2} ${fn}:[${calls}]"; fi
done
if [ "${ok2}" -eq 1 ]; then
    pass "(2) kbd_input.c's sinks call only the menu's filter and the port's push (sink_event -> am_disk_menu_filter_key, am_input_port_push_key; sink_reset -> am_disk_menu_reset, _push_reset; sink_pointing -> am_disk_menu_filter_pointing, _push_pointing; each push on &g_port, each menu call on &g_disk_menu, &g_port); sink_host calls only am_disk_menu_host and pushes nothing (ADR-0086 D2.1)"
else
    fail "(2) a sink calls something other than its filter and its one push:${why2}"
fi

# --- (3) the Kickstart loop's boundary ---------------------------------------
KS=$(fbody "${GC}" '^int guest_run_kickstart\(')
L_STEP0=$(lnum "${KS}" 'am_status_t st = am_machine_step\(m\);')
L_WS=$(lnum "${KS}" 'am_line_watch_step\(&watch, m\)')
L_IF=$(lnum "${KS}" 'if \(b & AM_LINE_WATCH_LINE\) \{')
L_FLD=$(lnum "${KS}" '(^|[^a-zA-Z_])on_field\(ctx\);')
L_BND=$(lnum "${KS}" '(^|[^a-zA-Z_])on_boundary\(ctx\);')
N_FLD=$(printf '%s\n' "${KS}" | grep -cE '(^|[^a-zA-Z_])on_field\(' || true)
N_BND=$(printf '%s\n' "${KS}" | grep -cE '(^|[^a-zA-Z_])on_boundary\(' || true)
L_RB=""
if [ -n "${L_FLD}" ] && [ -n "${L_BND}" ]; then
    mx=${L_FLD}; [ "${L_BND}" -gt "$mx" ] && mx=${L_BND}
    L_RB=$(printf '%s\n' "${KS}" | awk -v m="$mx" 'NR > m && /am_line_watch_rebase\(&watch, m\)/ {print NR; exit}')
fi
E_IF=""; [ -n "${L_IF}" ] && E_IF=$(blockend "${KS}" "${L_IF}")
N_LF=$(printf '%s\n' "${KS}" | grep -c 'last_frame' || true)
if [ -n "${L_STEP0}" ] && [ -n "${L_WS}" ] && [ -n "${L_IF}" ] && [ -n "${L_FLD}" ] && [ -n "${L_BND}" ] && [ -n "${L_RB}" ] && [ -n "${E_IF}" ] \
   && [ "${N_FLD}" -eq 1 ] && [ "${N_BND}" -eq 1 ] && [ "${N_LF}" -eq 0 ] \
   && [ "${L_STEP0}" -lt "${L_WS}" ] && [ "${L_WS}" -lt "${L_IF}" ] && [ "${L_IF}" -lt "${L_FLD}" ] && [ "${L_IF}" -lt "${L_BND}" ] \
   && [ "${L_RB}" -lt "${E_IF}" ]; then
    pass "(3) guest_run_kickstart calls on_field and on_boundary (once each) only inside the block taken when am_line_watch_step reports a closed line, then am_line_watch_rebase; last_frame is gone from it"
else
    fail "(3) the Kickstart loop's boundary: step='${L_STEP0}' watch='${L_WS}' if-line='${L_IF}' on_field='${L_FLD}'(x${N_FLD}) on_boundary='${L_BND}'(x${N_BND}) rebase after them='${L_RB}' block end='${E_IF}' last_frame mentions=${N_LF}"
fi

# --- (4) the port's order -----------------------------------------------------
# R0524 (ADR-0068 A1, amending D8's check (4)): two parts, both must hold.
# Positions are character offsets in the comment-stripped body, so two
# statements on one line are ordered by column.
offs() { OFFRE="$2" perl -0777 -ne 'if (/$ENV{OFFRE}/) { print $-[0] }' <<<"$1"; }
# strictly increasing and all present; prints the list, returns 1 on a miss or a disorder
incr() { local v prev=-1 ok=0; for v in "$@"; do case "$v" in x) ok=1; break;; esac; if [ "$v" -le "$prev" ]; then ok=1; break; fi; prev=$v; done; return $ok; }
# [Amended by ADR-0068 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); specs/usb_two_players.txt revision 4, TP-3.8 (e): amended where it lives, by name, in
#  the R0578 Gate 3 record. port_take now holds an AM_CORES_USB_PAD2 branch (the classes 2, 1, 0 and player 2's SW) beside the base's text under #else; this check reads both branches of
#  every #if, so (4b)'s first-match offsets crossed the two branches. (4b) reads port_take in the macro-OFF view (tests/r0542_frozen_view.py off_view: the AM_CORES* conditionals
#  resolved OFF, which T-ID (e) (i) shows is the base's text); the ON branch's order (SW, player 2's SW, the classes 2, 1, 0, then RESET) is T-PORT's (r0578_tp_port, mutant M37).
#  Nothing else changes: (4a) and every other check read the file as before.]
PCOFF=$(python3 -I -B -c 'import sys; sys.path.insert(0, sys.argv[1]); import r0542_frozen_view as V; sys.stdout.write(V.off_view(sys.stdin.read()))' "${ROOT}/tests" < "${PORT}" \
        | sed -e 's://.*$::' | perl -0777 -pe 's{/\*.*?\*/}{}gs')
PT=$(fbody "${PCOFF}" '^static bool port_take\(')
# (4a) the boundary's order
A4=('am_kbd_model_tick\(port->kbd, field_us\)' 'am_pointing_model_field\(port->ptr\)' 'memset\(&cur, 0, sizeof cur\);' 'while \(port_take\(port, &cur, &e\)\) \{'
    'port_key\(port, e\.u\.key\);' 'am_kbd_reset_asserted\(' 'am_machine_reset\(machine\)' 'if \(st == AM_OK && port->on_machine_reset != NULL\)'
    'port->on_machine_reset\(port->reset_ctx\)' 'am_kbd_model_reset\(port->kbd\)')
seq4a=""
for re in "${A4[@]}"; do v=$(offs "${PB}" "$re"); seq4a="${seq4a} ${v:-x}"; done
n_take=$(printf '%s\n' "${PB}" | grep -cE '(^|[^a-zA-Z_])port_take\(' || true)
L_WH=$(lnum "${PB}" 'while \(port_take\(port, &cur, &e\)\) \{')
DISP=""; [ -n "${L_WH}" ] && DISP=$(printf '%s\n' "${PB}" | sed -n "${L_WH},$(blockend "${PB}" "${L_WH}")p")
d_key=$(printf '%s\n' "${DISP}" | grep -oE 'port_key\(port, e\.u\.key\)' | wc -l)
d_rst=$(printf '%s\n' "${DISP}" | grep -oE 'port_reset\(port\)' | wc -l)
d_ptr=$(printf '%s\n' "${DISP}" | grep -oE 'port_pointing\(port,' | wc -l)
ok4a=1
incr ${seq4a} || ok4a=0
[ "${n_take}" -eq 1 ] && [ "${d_key}" -eq 1 ] && [ "${d_rst}" -eq 1 ] && [ "${d_ptr}" -eq 1 ] || ok4a=0
# (4b) the hand-off's order
B4=('cur->n = port->count;' '\*out = port->q\[port->head\];' 'port->head = \(port->head \+ 1u\) % AM_INPUT_PORT_CAP;' 'port->count--;' 'if \(!port->recovering\)'
    'port->recovering = 0u;' 'uint8_t code = cur->code\+\+;' 'bit_get\(port->down, code\)' 'bit_clr\(port->down, code\);' 'out->u\.key\.kind = AM_KBD_EV_BREAK;'
    'out->u\.ptr\.kind = AM_PTR_EV_BTN;' 'out->u\.ptr\.kind = AM_PTR_EV_SW;' 'uint8_t d = cur->dev\+\+;' 'port->dev_pending\[d\] = 0u;'
    'out->u\.ptr\.kind = AM_PTR_EV_DEV_STATUS;' 'port->reset_pending = 0u;' 'out->kind = \(uint8_t\)AM_INPUT_EV_RESET;')
seq4b=""
for re in "${B4[@]}"; do v=$(offs "${PT}" "$re"); seq4b="${seq4b} ${v:-x}"; done
n_clr=$(printf '%s\n' "${PT}" | grep -cE 'port->recovering = 0u;' || true)
first_clr=$(OFFPT="${PT}" perl -0777 -e '$_ = $ENV{OFFPT}; print((/if \(!port->recovering\) \{[^{}]*\}\s*port->recovering = 0u;/) ? 1 : 0)')
ok4b=1
[ -n "${PT}" ] || ok4b=0
incr ${seq4b} || ok4b=0
[ "${n_clr}" -eq 1 ] && [ "${first_clr}" = 1 ] || ok4b=0
if [ "${ok4a}" -eq 1 ] && [ "${ok4b}" -eq 1 ]; then
    pass "(4) am_input_port_boundary: the tick, the hook, the take loop with its one dispatch, then the machine reset, the callback only on AM_OK, the model reset; port_take: the queue (the head advanced before the yield), the flag cleared first, the BREAKs ascending, BTN, SW, the DEV_STATUS, the RESET"
else
    fail "(4) (4a: $([ "${ok4a}" -eq 1 ] && echo ok || echo FAILED)) boundary order (tick hook memset take-loop event ask reset ok callback model): [${seq4a# }]; port_take calls ${n_take} (want 1); the dispatch holds key=${d_key} reset=${d_rst} pointing=${d_ptr} (want 1 each); (4b: $([ "${ok4b}" -eq 1 ] && echo ok || echo FAILED)) port_take order (n queue head count recovering-if recovering-clear code bit_get bit_clr BREAK BTN SW dev dev_pending DEV RESET-clear RESET): [${seq4b# }]; recovering clears ${n_clr} (want 1), the one right after the if block=${first_clr}"
fi

# --- (5) the exporter -------------------------------------------------------
RUN=$(fbody "${RC}" '^int rx_run\(')
L_LOOP=$(lnum "${RUN}" 'while \(s->field < opt->fields\) \{')
E_LOOP=""; [ -n "${L_LOOP}" ] && E_LOOP=$(blockend "${RUN}" "${L_LOOP}")
L_EV=$(lnum "${RUN}" 'int r = apply_event\(s, &events\[next_ev\], log\);')
L_SK=$(lnum "${RUN}" 'SKIPPED-late')
L_BA=$(lnum "${RUN}" 'am_machine_line_barriers\(&s->m, &s->line\)')
L_AD=$(lnum "${RUN}" 'am_machine_line_advance\(&s->m, &s->line\)')
L_BT=""; [ -n "${E_LOOP}" ] && L_BT=$(printf '%s\n' "${RUN}" | awk -v e="${E_LOOP}" 'NR > e && /am_machine_line_barriers\(&s->m, &s->line\)/ {print NR; exit}')
L_END=$(lnum "${RUN}" '"END fields')
N_BA=$(printf '%s\n' "${RUN}" | grep -c 'am_machine_line_barriers(' || true)
N_OLD=$(printf '%s\n' "${RC}" | grep -cE '(^|[^a-zA-Z_])am_machine_line\(' || true)
L_AT=$(lnum "${RUN}" 'am_line_attach\(&s->m, &s->line\)')
L_RS=$(lnum "${RUN}" 'am_machine_reset\(&s->m\)')
L_KI=$(lnum "${RUN}" 'am_kbd_model_init\(&s->kbd\)')
RX_DET=$(printf '%s\n' "${RUN}" | grep -cE '#define RX_DETACH\(\) \(void\)am_line_detach\(&s->m, &s->line\)' || true)
n_ret=0; n_det=0
if [ -n "${L_AT}" ] && [ -n "${L_KI}" ]; then
    seg=$(printf '%s\n' "${RUN}" | sed -n "$((L_AT + 1)),$((L_KI - 1))p")
    n_ret=$(printf '%s\n' "$seg" | grep -oE 'return [0-9]+;' | wc -l)
    n_det=$(printf '%s\n' "$seg" | grep -oE 'RX_DETACH\(\); return [0-9]+;' | wc -l)
fi
ok5=1
for v in "${L_LOOP}" "${E_LOOP}" "${L_EV}" "${L_SK}" "${L_BA}" "${L_AD}" "${L_BT}" "${L_END}" "${L_AT}" "${L_RS}" "${L_KI}"; do [ -z "$v" ] && ok5=0; done
if [ "$ok5" -eq 1 ]; then
    { [ "${L_LOOP}" -lt "${L_EV}" ] && [ "${L_EV}" -lt "${L_SK}" ] && [ "${L_SK}" -lt "${L_BA}" ] && [ "${L_BA}" -lt "${L_AD}" ] && [ "${L_AD}" -lt "${E_LOOP}" ] \
      && [ "${L_BT}" -lt "${L_END}" ] && [ "${N_BA}" -eq 2 ] && [ "${N_OLD}" -eq 0 ] \
      && [ "${L_AT}" -lt "${L_RS}" ] && [ "${RX_DET}" -eq 1 ] && [ "${n_ret}" -ge 1 ] && [ "${n_ret}" -eq "${n_det}" ]; } || ok5=0
fi
if [ "$ok5" -eq 1 ]; then
    pass "(5) refexport.c (new machine): in the loop the events block, the SKIPPED-late line, then am_machine_line_barriers, then am_machine_line_advance; once more after the loop; no am_machine_line call left; am_line_attach precedes am_machine_reset and each of the ${n_ret} early returns after it detaches first"
else
    fail "(5) the exporter's loop: loop='${L_LOOP}'..'${E_LOOP}' events='${L_EV}' skipped='${L_SK}' barriers='${L_BA}' advance='${L_AD}' trailing='${L_BT}' END='${L_END}' barriers calls=${N_BA} (want 2) old line calls=${N_OLD}; attach='${L_AT}' reset='${L_RS}' RX_DETACH defined=${RX_DET} early returns ${n_ret}, detaching ${n_det}"
fi

# --- (6) the callbacks call nothing forbidden ------------------------------
cb_reset=$(printf '%s\n' "${MC}" | grep -oE 'kbd_input_port\(\)->on_machine_reset = [a-zA-Z_][a-zA-Z0-9_]*;' | sed -E 's/.*= ([a-zA-Z_0-9]+);/\1/' | sort -u)
cb_obs=$(printf '%s\n' "${DC}" | grep -oE 'g_port\.observer = [a-zA-Z_][a-zA-Z0-9_]*;' | sed -E 's/.*= ([a-zA-Z_0-9]+);/\1/' | sort -u)
cb_rec=$(printf '%s\n' "${DC}" | grep -oE 'g_port\.record = [a-zA-Z_][a-zA-Z0-9_]*;' | sed -E 's/.*= ([a-zA-Z_0-9]+);/\1/' | sort -u)   # R0522
ALLC=$(for f in "${ROOT}"/src/hal/rpi4/*.c "${ROOT}/src/hal/am_input_record.c"; do strip "$f"; done)
check_cb() {   # text-of-file name [pattern] -> prints the offending calls, or nothing
    local b called c sub pat="${3:-${FORBID}}"
    b=$(fbody "$1" "^static void $2\\(")
    [ -z "$b" ] && { echo "missing:$2"; return; }
    printf '%s\n' "$b" | grep -oE "${pat}" | sed "s/^/$2:/"
    called=$(printf '%s\n' "$b" | sed '1d' | grep -oE '[a-zA-Z_][a-zA-Z0-9_]*[[:space:]]*\(' | sed -E 's/[[:space:]]*\($//' | grep -vxE 'if|while|for|switch|return|sizeof' | sort -u)
    for c in $called; do
        sub=$(printf '%s\n' "${ALLC}" | awk -v re="^[a-zA-Z_].*[^a-zA-Z0-9_]${c}\\\\(" '$0 ~ re && $0 !~ /;[[:space:]]*$/ {on=1} on {print} on && /^}/ {on=0}')
        printf '%s\n' "$sub" | grep -oE "${pat}" | sed "s/^/$2->$c:/"
    done
}
# R0522 (ADR-0070 D3): the record sink's list - check (6)'s, plus the port's pushes
FORBID_REC='(^|[^a-zA-Z_])(am_machine_step|am_machine_line[a-z_]*|am_kbd_post_event|am_kbd_post_reset|am_kbd_model_tick|am_kbd_model_reset|am_pointing_post|am_pointing_model_field|am_input_port_push_[a-z]+)\('
viol=""
if [ -n "${cb_reset}" ] && [ -n "${cb_obs}" ] && [ -n "${cb_rec}" ]; then
    for n in ${cb_reset}; do viol="${viol}$(check_cb "${MC}" "$n")"; done
    for n in ${cb_obs}; do viol="${viol}$(check_cb "${DC}" "$n")"; done
    for n in ${cb_rec}; do viol="${viol}$(check_cb "${DC}" "$n" "${FORBID_REC}")"; done
fi
if [ -n "${cb_reset}" ] && [ -n "${cb_obs}" ] && [ -n "${cb_rec}" ] && [ -z "${viol}" ]; then
    pass "(6) the port's callbacks as the board installs them - on_machine_reset = ${cb_reset} (main.c), observer = ${cb_obs} (kbd_input.c), record = ${cb_rec} (kbd_input.c, the hash image; R0522) - call no am_machine_step, am_machine_line* or model entry point, and the sink no push, themselves or one call deep"
else
    fail "(6) on_machine_reset='${cb_reset}' observer='${cb_obs}' record='${cb_rec}'; forbidden calls: ${viol:- none (a callback is not installed)}"
fi

# --- (7) the halt -------------------------------------------------------------
L_H=""; L_R2=""
if [ -n "${L_RB}" ]; then
    L_H=$(printf '%s\n' "${KS}" | awk -v s="${L_RB}" 'NR > s && /if \(g_ks_halt_requested\) \{/ {print NR; exit}')
fi
[ -n "${L_H}" ] && L_R2=$(printf '%s\n' "${KS}" | awk -v s="${L_H}" 'NR > s && /return 2;/ {print NR; exit}')
E_H=""; [ -n "${L_H}" ] && E_H=$(blockend "${KS}" "${L_H}")
REQ=$(fbody "${GC}" '^void guest_request_halt\(void\)' | grep -c 'g_ks_halt_requested = 1;' || true)
KF=$(fbody "${MC}" '^static void ks_field\(void \*ctx\)')
L_PB=$(lnum "${KF}" 'st = am_input_port_boundary\(kbd_input_port\(\), &g_machine, 1, AM_KS_FIELD_US\);')
L_NOK=$(lnum "${KF}" 'if \(st != AM_OK\) \{')
L_GRH=$(lnum "${KF}" 'guest_request_halt\(\);')
if [ -n "${L_H}" ] && [ -n "${L_R2}" ] && [ -n "${E_H}" ] && [ -n "${E_IF}" ] && [ "${L_R2}" -lt "${E_H}" ] && [ "${L_H}" -lt "${E_IF}" ] && [ "${REQ}" -eq 1 ] \
   && [ -n "${L_PB}" ] && [ -n "${L_NOK}" ] && [ -n "${L_GRH}" ] && [ "${L_PB}" -lt "${L_NOK}" ] && [ "${L_NOK}" -lt "${L_GRH}" ]; then
    pass "(7) the Kickstart loop checks guest_request_halt()'s flag after the callbacks and the rebase and returns 2; ks_field requests the halt when the port's /KBRST reset fails"
else
    fail "(7) the halt: check='${L_H}' return 2='${L_R2}' its block end='${E_H}' boundary block end='${E_IF}' guest_request_halt sets the flag=${REQ}; ks_field: boundary='${L_PB}' not-OK='${L_NOK}' request='${L_GRH}'"
fi

if [ "${FAIL}" -eq 0 ]; then
    pass "the HAL-side models are entered at the boundary only, in Sec 17.3's order, and the exporter hashes after its input steps"
fi
exit "${FAIL}"
