#!/usr/bin/env bash
#
# check_board_hash.sh
#
# R0522 (ADR-0070 D9, ratified 2026-10-04) - THE BOARD'S HASH IMAGE IS WIRED
# AS THE HOST HARNESS MODELS IT.
#
# WHY A SOURCE-LEVEL GUARD. guest.c, main.c and kbd_input.c compile in the
# CROSS target only. R0522's test_board_method drives the machine as the
# board's loop does and compiles the board's own board_hash.c; what no host
# test can reach is that the real loop is wired the way that harness is. These
# clauses tie the two:
#
#   (1) the record sink's path never waits - record_sink (kbd_input.c) calls
#       only the fold, the format, the two guest.c accessors and bh_append, and
#       bh_append reaches no wait, no wait hook and no uart0 call - and
#       ks_drain alone calls bh_wait;
#   (2) guest.c captures the boundary's key at entry - watch.fields and
#       timing.vpos - and calls bh_boundary_key BEFORE on_field/on_boundary;
#       bh_boundary_key (board_hash.c) emits [BK] by D4's two rules: a key
#       less than or equal to the previous one, a field count advanced by
#       more than 1;
#   (3) the attach sits between the ROM load and the reset, the barriers call
#       after the callbacks and before the rebase, failing into
#       guest_request_halt, with the [BH] lines appended after it returns;
#   (4) model_hash is written in exactly two places, ks_boundary and ks_field,
#       each the statement right after am_input_port_boundary returns, and
#       nowhere else in src/hal;
#   (5) the port calls the sink at exactly the three entry points - right
#       after am_kbd_post_event, am_kbd_post_reset and am_pointing_post, which
#       the boundary's one dispatch reaches for the queue's events and the
#       recovery's alike (port_take yields all three kinds in its recovery
#       stages) - and nowhere for the tick, the hook or the resets
#       (am_input_port_boundary and port_take record nothing themselves)
#       [R0524, ADR-0068 Amendment A1 amending ADR-0070 D9: the pop loop and
#       the recovery are now one dispatch over what port_take yields];
#   (6) the sink prints nothing (no uart0 call in it or one call deep);
#   (7) the swap gesture is refused in the hash image: ks_field's
#       AMINDS_BOARD_HASH branch prints and does not swap, and ks_disk_swap
#       is compiled only without the option;
#   (8) with the option OFF none of it is compiled: every line attach,
#       barriers call, bh_* and am_inrec_* call and the record install in
#       guest.c, main.c and kbd_input.c lies inside an AMINDS_BOARD_HASH
#       conditional, and the rpi4 CMakeLists adds board_hash.c and the record
#       unit only under if(AMINDS_BOARD_HASH);
#   (9) AM_KS_FIELD_US (main.c) == RX_FIELD_US (refexport.c);
#  (10) the models are initialised at the same point on both sides: after the
#       power-on insert, before the first step (main.c's ks_on_start and
#       guest.c's loop; refexport.c's rx_run);
#  (11) no float or double, outside comments, in src/machine or in the shared
#       record unit (Manifest v2.1 Sec 17.8's floating-point premise).
#  (12) [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D8.4 and D16]: the [BF] line's frame-hash tap of the hash-cores images H and W -
#       bh_frame_row and bh_frame_end (board_hash.c, under AM_CORES_FRAME_HASH) print nothing and
#       call only the hash (am_inrec_fnv) and set only the flag; fb_on_line's FIRST statement is
#       the tap `if (line != NULL) bh_frame_row(line->vpos, line->units, line->flags,
#       line->colour);` under AM_CORES_FRAME_HASH, and fb_on_frame calls bh_frame_end under the
#       same macro; the stage emits [BF] (bh_frame_pending, bh_frame_emit) right after
#       am_machine_step returns, under the same macro.
#  [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D8.4 and D16]: (8) reads AM_CORES_FRAME_HASH as a hash conditional too - CMake
#       defines it only with AMINDS_SMP_CORES AND AMINDS_BOARD_HASH (src/hal/rpi4/CMakeLists.txt),
#       so code under it is hash-image code - and scans am_fb_rpi4.c beside guest.c, main.c and
#       kbd_input.c.
#
# COMMENT-BLIND (R0387's rule: a stripper that produces nothing fails the
# check). SOURCE-LEVEL: #if is not evaluated - both branches of the option are
# read, which is what clause (8) needs. Mutation-tested at R0522's Gate 3
# (releases/R0522_Board_Hash/docs/gate3_implementation_notes.md); clause (5)'s
# R0524 amendment at R0524's Gate 3 (releases/R0524_Input_Host_Halves/, the
# mutants Q10-Q17 of tests/host/mutate_component_observation.sh).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT="${ROOT}/src/hal/am_input_port.c"
REC="${ROOT}/src/hal/am_input_record.c"
RECH="${ROOT}/include/aminds/am_input_record.h"
MAIN="${ROOT}/src/hal/rpi4/main.c"
GUEST="${ROOT}/src/hal/rpi4/guest.c"
DRV="${ROOT}/src/hal/rpi4/kbd_input.c"
BH="${ROOT}/src/hal/rpi4/board_hash.c"
CMK="${ROOT}/src/hal/rpi4/CMakeLists.txt"
RX="${ROOT}/tools/refexport/refexport.c"
FAIL=0

echo "=== Checking the board's hash image is wired as the host harness models it (R0522, ADR-0070 D9) ==="

for f in "${PORT}" "${REC}" "${RECH}" "${MAIN}" "${GUEST}" "${DRV}" "${BH}" "${CMK}" "${RX}"; do
    [ -f "$f" ] || { echo "  [FAIL] $f not found"; exit 1; }
done
strip() { sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{}gs'; }
PC=$(strip "${PORT}"); MC=$(strip "${MAIN}"); GC=$(strip "${GUEST}"); DC=$(strip "${DRV}"); BC=$(strip "${BH}"); RC=$(strip "${RX}"); UC=$(strip "${REC}")
for v in PC MC GC DC BC RC UC; do
    if [ -z "$(printf '%s' "${!v}" | tr -d '[:space:]')" ]; then
        echo "  [FAIL] the comment stripper produced nothing ($v) - refusing to pass on missing text"
        exit 1
    fi
done
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
fbody() { printf '%s\n' "$1" | awk -v re="$2" '$0 ~ re && $0 !~ /;[[:space:]]*$/ {on=1} on {print} on && /^}/ {exit}'; }
lnum() { printf '%s\n' "$1" | grep -nE -- "$2" | head -1 | cut -d: -f1; }
calls() { printf '%s\n' "$1" | sed '1d' | grep -oE '[a-zA-Z_][a-zA-Z0-9_]*[[:space:]]*\(' | sed -E 's/[[:space:]]*\($//' | grep -vxE 'if|while|for|switch|return|sizeof' | sort -u | tr '\n' ' '; }
# a function's body in any of the given texts
anybody() { local t; for t in "${@:2}"; do local b; b=$(fbody "$t" "^[a-zA-Z_].*[^a-zA-Z0-9_]$1\\("); [ -n "$b" ] && { printf '%s\n' "$b"; return; }; done; }

SINK=$(fbody "${DC}" '^static void record_sink\(')
APP=$(fbody "${BC}" '^void bh_append\(')
KS=$(fbody "${GC}" '^int guest_run_kickstart\(')

# --- (1) the sink's path never waits; ks_drain alone waits ---------------
SC=$(calls "${SINK}")
deep=""
for c in $(calls "${APP}"); do
    b=$(anybody "$c" "${BC}" "${UC}")
    deep="${deep}$(printf '%s\n' "$b" | grep -oE '(bh_wait|bh_drain|bh_flush|g_wait|uart0_[a-z_]+)\(' | tr '\n' ' ')"
done
self=$(printf '%s\n' "${APP}" | grep -oE '(bh_wait|bh_drain|bh_flush|g_wait|uart0_[a-z_]+)\(' | tr '\n' ' ')
N_WAIT=$(for f in $(find "${ROOT}/src/hal" -name '*.c' | sort); do strip "$f"; done | grep -cE '(^|[^a-zA-Z_])bh_wait\(\);' || true)
KD=$(fbody "${MC}" '^static void ks_drain\(void \*ctx\)')
N_WKD=$(printf '%s\n' "${KD}" | grep -cE '(^|[^a-zA-Z_])bh_wait\(\);' || true)
N_GW=$(printf '%s\n' "${BC}" | grep -cE '(^|[^a-zA-Z_])g_wait\(g_wait_ctx\)' || true)
WB=$(fbody "${BC}" '^void bh_wait\(void\)')
N_GWB=$(printf '%s\n' "${WB}" | grep -cE '(^|[^a-zA-Z_])g_wait\(g_wait_ctx\)' || true)
if [ -n "${SINK}" ] && [ -n "${APP}" ] && [ "${SC}" = "am_inrec_fold am_inrec_format bh_append guest_boundary_key guest_line_terms " ] \
   && [ -z "${deep}" ] && [ -z "${self}" ] && [ "${N_WAIT}" -eq 1 ] && [ "${N_WKD}" -eq 1 ] && [ "${N_GW}" -eq 1 ] && [ "${N_GWB}" -eq 1 ]; then
    pass "(1) record_sink calls only the fold, the format, guest_line_terms, guest_boundary_key and bh_append; bh_append reaches no wait, wait hook or uart0 call; bh_wait is called once in src/hal, by ks_drain, and only it runs the wait hook"
else
    fail "(1) the sink's path: record_sink calls [${SC}]; bh_append reaches [${self}${deep}]; bh_wait calls in src/hal ${N_WAIT} (want 1), in ks_drain ${N_WKD}; wait-hook calls in board_hash.c ${N_GW}, in bh_wait ${N_GWB}"
fi

# --- (2) the key at entry, [BK] by both rules -----------------------------
L_IF=$(lnum "${KS}" 'if \(b & AM_LINE_WATCH_LINE\) \{')
L_KF=$(lnum "${KS}" 'g_ks_key_field = watch\.fields;')
L_KL=$(lnum "${KS}" 'g_ks_key_line = m->timing\.vpos;')
L_BK=$(lnum "${KS}" 'bh_boundary_key\(g_ks_key_field, g_ks_key_line\);')
L_FLD=$(lnum "${KS}" '(^|[^a-zA-Z_])on_field\(ctx\);')
L_BND=$(lnum "${KS}" '(^|[^a-zA-Z_])on_boundary\(ctx\);')
BKB=$(fbody "${BC}" '^void bh_boundary_key\(')
R1=$(printf '%s\n' "${BKB}" | tr -d ' \n' | grep -c 'if(field<g_prev_field||(field==g_prev_field&&line<=g_prev_line)||field>g_prev_field+1u){' || true)
R2=$(printf '%s\n' "${BKB}" | tr -d ' \n' | grep -c 'bh_append(buf);}}g_prev_field=field;g_prev_line=line;}' || true)
ok2=1
for v in "${L_IF}" "${L_KF}" "${L_KL}" "${L_BK}" "${L_FLD}" "${L_BND}"; do [ -z "$v" ] && ok2=0; done
if [ "${ok2}" -eq 1 ]; then
    { [ "${L_IF}" -lt "${L_KF}" ] && [ "${L_KF}" -lt "${L_BK}" ] && [ "${L_KL}" -lt "${L_BK}" ] && [ "${L_BK}" -lt "${L_FLD}" ] && [ "${L_BK}" -lt "${L_BND}" ]; } || ok2=0
fi
if [ "${ok2}" -eq 1 ] && [ "${R1}" -eq 1 ] && [ "${R2}" -eq 1 ]; then
    pass "(2) guest.c captures watch.fields and timing.vpos at boundary entry and calls bh_boundary_key before on_field/on_boundary; bh_boundary_key emits [BK] on a key <= the previous one or a field count advanced by more than 1, then takes the key as the previous"
else
    fail "(2) the key: line-if='${L_IF}' field='${L_KF}' line='${L_KL}' bh_boundary_key='${L_BK}' on_field='${L_FLD}' on_boundary='${L_BND}'; the two rules=${R1}, the previous key updated after the [BK]=${R2}"
fi

# --- (3) the attach, the barriers ------------------------------------------
L_LOAD=$(lnum "${KS}" 'am_memory_load_rom\(&m->memory, k_kickstart_rom,')
L_ATT=$(lnum "${KS}" 'am_line_attach\(m, &g_ks_line\)')
L_RST=$(lnum "${KS}" 'am_machine_reset\(m\) != AM_OK')
L_BAR=$(lnum "${KS}" 'if \(am_machine_line_barriers\(m, &g_ks_line\) != AM_OK\) \{')
L_HLT=$(printf '%s\n' "${KS}" | awk -v s="${L_BAR:-999999}" 'NR > s && /guest_request_halt\(\);/ {print NR; exit}')
L_DONE=$(lnum "${KS}" 'bh_barriers_done\(\);')
# the first rebase after the callbacks: the barriers and the [BH] lines must sit before it
L_RB=""
if [ -n "${L_FLD}" ] && [ -n "${L_BND}" ]; then
    mx=${L_FLD}; [ "${L_BND}" -gt "$mx" ] && mx=${L_BND}
    L_RB=$(printf '%s\n' "${KS}" | awk -v s="$mx" 'NR > s && /am_line_watch_rebase\(&watch, m\);/ {print NR; exit}')
fi
N_ATT=$(printf '%s\n' "${GC}" | grep -c 'am_line_attach(' || true)
N_BAR=$(printf '%s\n' "${GC}" | grep -c 'am_machine_line_barriers(' || true)
ok3=1
for v in "${L_LOAD}" "${L_ATT}" "${L_RST}" "${L_BAR}" "${L_HLT}" "${L_DONE}" "${L_RB}" "${L_FLD}" "${L_BND}"; do [ -z "$v" ] && ok3=0; done
if [ "${ok3}" -eq 1 ]; then
    { [ "${L_LOAD}" -lt "${L_ATT}" ] && [ "${L_ATT}" -lt "${L_RST}" ] && [ "${L_FLD}" -lt "${L_BAR}" ] && [ "${L_BND}" -lt "${L_BAR}" ] \
      && [ "${L_BAR}" -lt "${L_HLT}" ] && [ "${L_HLT}" -lt "${L_DONE}" ] && [ "${L_DONE}" -lt "${L_RB}" ] && [ "${N_ATT}" -eq 1 ] && [ "${N_BAR}" -eq 1 ]; } || ok3=0
fi
if [ "${ok3}" -eq 1 ]; then
    pass "(3) guest.c attaches its line between the ROM load and the reset, and calls the barriers after the callbacks and before the rebase (a failure requests the halt), then appends the closed fields' [BH] lines"
else
    fail "(3) load='${L_LOAD}' attach='${L_ATT}'(x${N_ATT}) reset='${L_RST}' on_field='${L_FLD}' on_boundary='${L_BND}' barriers='${L_BAR}'(x${N_BAR}) halt='${L_HLT}' [BH] lines='${L_DONE}' rebase='${L_RB}'"
fi

# --- (4) model_hash: once per boundary, after the port's boundary -----------
N_MH=$(for f in $(find "${ROOT}/src/hal" -name '*.c' | sort); do strip "$f"; done | grep -cE 'model_hash[[:space:]]*=' || true)
after_pb() {   # function-body regex -> the first code line after its am_input_port_boundary call
    fbody "${MC}" "$1" | grep -v '^[[:space:]]*#' | grep '[^[:space:]]' | awk '/am_input_port_boundary\(/ {getline; print; exit}'
}
A_B=$(after_pb '^static void ks_boundary\(void \*ctx\)')
A_F=$(after_pb '^static void ks_field\(void \*ctx\)')
MH='guest_line_terms\(\)->model_hash =$'
if [ "${N_MH}" -eq 2 ] && printf '%s\n' "${A_B}" | grep -qE "${MH}" && printf '%s\n' "${A_F}" | grep -qE "${MH}"; then
    pass "(4) model_hash is written twice in src/hal - in ks_boundary and in ks_field, each the statement right after am_input_port_boundary"
else
    fail "(4) model_hash writes in src/hal: ${N_MH} (want 2); after the port's boundary in ks_boundary: '${A_B}', in ks_field: '${A_F}'"
fi

# --- (5) the sink at exactly the three entry points ------------------------
N_CB=$(printf '%s\n' "${PC}" | grep -c 'port->record(' || true)
PR=$(fbody "${PC}" '^static void port_record\(')
N_PRC=$(printf '%s\n' "${PR}" | grep -c 'port->record(port->record_ctx, &r);' || true)
N_PR=$(printf '%s\n' "${PC}" | grep -cE '(^|[^a-zA-Z_])port_record\(port,' || true)
PK=$(fbody "${PC}" '^static void port_key\(')
PRS=$(fbody "${PC}" '^static void port_reset\(')
PP=$(fbody "${PC}" '^static void port_pointing\(')
k1=$(printf '%s\n' "${PK}" | awk '/am_kbd_post_event\(port->kbd, ev\)/ {a=NR} /port_record\(port,/ {b=NR} END {print (a && b > a) ? 1 : 0}')
k2=$(printf '%s\n' "${PRS}" | awk '/am_kbd_post_reset\(port->kbd\)/ {a=NR} /port_record\(port, AM_INREC_KEY_RESET/ {b=NR} END {print (a && b > a) ? 1 : 0}')
k3=$(printf '%s\n' "${PP}" | awk '/am_pointing_post\(port->ptr, ev\)/ {a=NR} /port_record\(port,/ {b=NR} END {print (a && b > a) ? 1 : 0}')
PB=$(fbody "${PC}" '^am_status_t am_input_port_boundary\(')
N_PBREC=$(printf '%s\n' "${PB}" | grep -cE 'port_record\(|->record\(' || true)
N_DIRECT=$(printf '%s\n' "${PB}" | grep -cE 'am_kbd_post_event\(|am_kbd_post_reset\(|am_pointing_post\(' || true)
# R0524: the boundary's one dispatch (the while (port_take( block) holds each of the three
# calls exactly once; port_take's recovery stages yield all three kinds and its queue
# stage yields stored events; port_take enters no model and records nothing
PT=$(fbody "${PC}" '^static bool port_take\(')
L_WH=$(lnum "${PB}" 'while \(port_take\(')
DISP=""
if [ -n "${L_WH}" ]; then
    E_WH=$(printf '%s\n' "${PB}" | awk -v s="${L_WH}" 'NR >= s { n = gsub(/\{/, "{"); m = gsub(/\}/, "}"); d += n - m; if (NR > s || n > 0) started = 1; if (started && d <= 0) { print NR; exit } }')
    DISP=$(printf '%s\n' "${PB}" | sed -n "${L_WH},${E_WH}p")
fi
d_one=1
for fn in 'port_key\(port' 'port_reset\(port' 'port_pointing\(port'; do
    [ "$(printf '%s\n' "${DISP}" | grep -oE "${fn}" | wc -l)" -eq 1 ] || d_one=0
done
PT_RECOV=$(printf '%s\n' "${PT}" | awk '/port->recovering = 0u;/ {on=1} on {print}')
PT_QUEUE=$(printf '%s\n' "${PT}" | awk '/port->recovering = 0u;/ {exit} {print}')
t_rec=1
for k in AM_INPUT_EV_KEY AM_INPUT_EV_POINTING AM_INPUT_EV_RESET; do
    printf '%s\n' "${PT_RECOV}" | grep -q "${k}" || t_rec=0
done
printf '%s\n' "${PT_QUEUE}" | grep -qF '*out = port->q[port->head];' || t_rec=0
t_nomodel=1
printf '%s\n' "${PT}" | grep -qE '(^|[^a-zA-Z_])(am_kbd_post_event|am_kbd_post_reset|am_pointing_post|port_record)\(' && t_nomodel=0
[ -n "${PT}" ] || { t_rec=0; t_nomodel=0; }
reach=1
[ "${d_one}" -eq 1 ] && [ "${t_rec}" -eq 1 ] && [ "${t_nomodel}" -eq 1 ] || reach=0
if [ "${N_CB}" -eq 1 ] && [ "${N_PRC}" -eq 1 ] && [ "${N_PR}" -eq 3 ] && [ "${k1}" = 1 ] && [ "${k2}" = 1 ] && [ "${k3}" = 1 ] \
   && [ "${N_PBREC}" -eq 0 ] && [ "${N_DIRECT}" -eq 0 ] && [ "${reach}" -eq 1 ]; then
    pass "(5) the port calls the sink in one place (port_record), from exactly three sites - right after am_kbd_post_event, am_kbd_post_reset and am_pointing_post - which the boundary's one dispatch reaches for the queue's events and the recovery's alike (port_take yields all three kinds in its recovery stages); am_input_port_boundary and port_take record nothing themselves"
else
    fail "(5) sink calls ${N_CB} (want 1), in port_record ${N_PRC}; port_record call sites ${N_PR} (want 3); after the entry point: key=${k1} reset=${k2} pointing=${k3}; in the boundary itself: records ${N_PBREC}, entry points ${N_DIRECT} (want 0, 0); the one dispatch holds each of the three calls once=${d_one}; port_take's recovery yields all three kinds and its queue stage the stored events=${t_rec}; port_take enters no model and records nothing=${t_nomodel}"
fi

# --- (6) the sink prints nothing ------------------------------------------------
p6=$(printf '%s\n' "${SINK}" | grep -oE 'uart0_[a-z_]+\(' | tr '\n' ' ')
for c in $(calls "${SINK}"); do
    b=$(anybody "$c" "${DC}" "${BC}" "${GC}" "${UC}")
    p6="${p6}$(printf '%s\n' "$b" | grep -oE 'uart0_[a-z_]+\(' | tr '\n' ' ')"
done
if [ -n "${SINK}" ] && [ -z "${p6}" ]; then
    pass "(6) record_sink prints nothing - no uart0 call in it or in what it calls"
else
    fail "(6) record_sink reaches [${p6}]"
fi

# --- (7) the swap refused --------------------------------------------------------
KF=$(sed -n '/^static void ks_field(void \*ctx)/,/^}/p' "${MAIN}" | sed -e 's://.*$::' | perl -0777 -pe 's{/\*.*?\*/}{}gs')
BR=$(printf '%s\n' "${KF}" | awk '/am_disk_select_take\(/ {t=1} t && /^#ifdef AMINDS_BOARD_HASH/ {on=1; next} on && /^#else/ {exit} on {print}')
# [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D7.1; spec 10.3 F-1:] ks_disk_swap returns its outcome (am_dm_outcome_t);
# the hash branch restores `current` through ks_dm_apply, whose name contains no "ks_disk_swap(".
DEFN=$(awk '/^#ifndef AMINDS_BOARD_HASH/ {g=1} /^static am_dm_outcome_t ks_disk_swap\(am_machine_t \*m, const char \*name\)$/ {print g+0; exit}' "${MAIN}")
if [ -n "${BR}" ] && printf '%s\n' "${BR}" | grep -q 'uart0_puts(' && ! printf '%s\n' "${BR}" | grep -q 'ks_disk_swap(' && [ "${DEFN}" = "1" ]; then
    pass "(7) the hash image refuses the swap gesture: ks_field's AMINDS_BOARD_HASH branch prints and does not swap; ks_disk_swap is compiled only without the option"
else
    fail "(7) the swap: the hash branch '${BR:0:80}...'; ks_disk_swap under #ifndef AMINDS_BOARD_HASH=${DEFN:-no}"
fi

# --- (8) with the option OFF, none of it ----------------------------------------------
# every hash-only reference inside an AMINDS_BOARD_HASH conditional (tracking
# nesting; #else of #ifdef AMINDS_BOARD_HASH is OFF, of #ifndef ON)
outside() {
    sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{ my $c = $&; $c =~ s/[^\n]//g; $c }gse' | awk -v f="${1#${ROOT}/}" '
        function on() { for (i = d; i >= 1; i--) if (st[i] != "") return st[i] == "on"; return 0 }
        /^[[:space:]]*#[[:space:]]*if/ { d++; st[d] = ""; if ($0 ~ /#[[:space:]]*ifdef[[:space:]]+(AMINDS_BOARD_HASH|AM_CORES_FRAME_HASH)/) st[d] = "on"; else if ($0 ~ /#[[:space:]]*ifndef[[:space:]]+(AMINDS_BOARD_HASH|AM_CORES_FRAME_HASH)/) st[d] = "off"; next }
        /^[[:space:]]*#[[:space:]]*else/ { if (st[d] == "on") st[d] = "off"; else if (st[d] == "off") st[d] = "on"; next }
        /^[[:space:]]*#[[:space:]]*endif/ { delete st[d]; d--; next }
        /^[[:space:]]*#[[:space:]]*include/ { if ($0 ~ /board_hash\.h|am_build_identity\.h|am_input_record\.h/ && !on()) print f ":" NR; next }
        /am_line_attach\(|am_machine_line_barriers\(|(^|[^a-zA-Z_])bh_[a-z_]+\(|am_inrec_[a-z_]+\(|g_ks_line|kbd_input_bind_record|guest_line_terms|guest_boundary_key|AM_BUILD_ID/ { if (!on()) print f ":" NR }'
}
O8="$(outside "${GUEST}")$(outside "${MAIN}")$(outside "${DRV}")$(outside "${ROOT}/src/hal/rpi4/am_fb_rpi4.c")"   # R0542: and the framebuffer sink
CMKC=$(sed -e 's/#.*$//' "${CMK}")   # CMake comments out
CM8=$(printf '%s\n' "${CMKC}" | awk '/^if\(AMINDS_BOARD_HASH\)/ {d=1} d && /^endif\(\)/ {d=0} /board_hash\.c|am_input_record\.c|build_identity/ && !d {print NR}' | tr '\n' ' ')
CM8b=$(printf '%s\n' "${CMKC}" | awk '/^if\(AMINDS_BOARD_HASH\)/ {d=1} d && /^endif\(\)/ {d=0} /board_hash\.c|am_input_record\.c/ && d {n++} END {print n+0}')
if [ -z "${O8}" ] && [ -z "${CM8}" ] && [ "${CM8b}" -ge 2 ]; then
    pass "(8) with AMINDS_BOARD_HASH OFF none of it is compiled: every attach, barriers call, bh_*/am_inrec_* call, accessor and record install in guest.c, main.c and kbd_input.c is inside the option's conditional, and CMake adds board_hash.c and the record unit only under if(AMINDS_BOARD_HASH)"
else
    fail "(8) hash-only references outside the option: ${O8:-none}; CMake lines outside if(AMINDS_BOARD_HASH): ${CM8:-none}; inside: ${CM8b} (want 2)"
fi

# --- (9) the field period, the same on both sides ------------------------------------
V1=$(printf '%s\n' "${MC}" | sed -n 's/^#define AM_KS_FIELD_US \([0-9]*\)u.*/\1/p')
V2=$(printf '%s\n' "${RC}" | sed -n 's/^#define RX_FIELD_US \([0-9]*\)u.*/\1/p')
if [ -n "${V1}" ] && [ "${V1}" = "${V2}" ]; then
    pass "(9) AM_KS_FIELD_US == RX_FIELD_US (${V1} us)"
else
    fail "(9) AM_KS_FIELD_US='${V1}' RX_FIELD_US='${V2}'"
fi

# --- (10) the models initialised at the same point -------------------------------------
KSS=$(fbody "${MC}" '^static void ks_on_start\(void \*ctx\)')
L_LD=$(lnum "${KSS}" 'ks_storage_load\(')
L_KI=$(lnum "${KSS}" 'am_kbd_model_init\(&g_kbd_model\)')
L_PI=$(lnum "${KSS}" 'am_pointing_model_init\(&g_pointing_model\)')
SL=$(fbody "${MC}" '^static void ks_storage_load\(am_machine_t \*m\)')
# R0525 (ADR-0068 A2, spec 5.3): the boot insert is the disk unit's, and the clause is TIGHTENED - the comment's own claim (one per
# branch of the option) is asserted rather than assumed: -ge 1 would pass with one branch's insert deleted
N_INS=$(printf '%s\n' "${SL}" | grep -c 'am_disk_io_insert(&g_disk_io, m)' || true)   # one per branch of the option
L_OS=$(lnum "${KS}" '(^|[^a-zA-Z_])on_start\(ctx\);')
L_WI=$(lnum "${KS}" 'am_line_watch_init\(&watch, m\);')
L_LOOP=$(lnum "${KS}" 'for \(;;\) \{')
RUN=$(fbody "${RC}" '^int rx_run\(')
L_XI=$(lnum "${RUN}" 'am_machine_disk_insert\(&s->m, &s->medium\)')
L_XK=$(lnum "${RUN}" 'am_kbd_model_init\(&s->kbd\)')
L_XP=$(lnum "${RUN}" 'am_pointing_model_init\(&s->ptr\)')
L_XL=$(lnum "${RUN}" 'while \(s->field < opt->fields\) \{')
ok10=1
for v in "${L_LD}" "${L_KI}" "${L_PI}" "${L_OS}" "${L_WI}" "${L_LOOP}" "${L_XI}" "${L_XK}" "${L_XP}" "${L_XL}"; do [ -z "$v" ] && ok10=0; done
if [ "${ok10}" -eq 1 ]; then
    { [ "${L_LD}" -lt "${L_KI}" ] && [ "${L_KI}" -lt "${L_PI}" ] && [ "${N_INS}" -eq 2 ] && [ "${L_OS}" -lt "${L_WI}" ] && [ "${L_WI}" -lt "${L_LOOP}" ] \
      && [ "${L_XI}" -lt "${L_XK}" ] && [ "${L_XK}" -lt "${L_XP}" ] && [ "${L_XP}" -lt "${L_XL}" ]; } || ok10=0
fi
if [ "${ok10}" -eq 1 ]; then
    pass "(10) the models are initialised after the power-on insert and before the first step on both sides (ks_on_start after ks_storage_load, called before the loop; rx_run after its insert, before its loop)"
else
    fail "(10) board: load='${L_LD}' kbd='${L_KI}' ptr='${L_PI}' insert in the load=${N_INS} on_start='${L_OS}' watch='${L_WI}' loop='${L_LOOP}'; exporter: insert='${L_XI}' kbd='${L_XK}' ptr='${L_XP}' loop='${L_XL}'"
fi
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 11.4] (10) in an AMINDS_EXT_DRIVES image: the
# DF1-DF3 power-on inserts (ks_xd_poweron, one per branch of the hash option) lie after DF0's - ks_xd_poweron is called only from ks_storage_load,
# never before DF0's insert - so before ks_on_start's model inits; the `[BM] df<K>` line is formatted only inside the insert's success test, after
# the insert; and refexport_xd's DF1-DF3 power-on inserts lie after DF0's and before its model inits.
PON=$(fbody "${MC}" '^static void ks_xd_poweron\(am_machine_t \*m\)')
N_XINS=$(printf '%s\n' "${PON}" | grep -c 'am_disk_io_insert(&g_xd_io\[k - 1u\], m)' || true)
N_PCALL=$(printf '%s\n' "${MC}" | grep -c 'ks_xd_poweron(m);' || true)
N_PCALL_SL=$(printf '%s\n' "${SL}" | grep -c 'ks_xd_poweron(m);' || true)
L_FIRSTP=$(lnum "${SL}" 'ks_xd_poweron\(m\);'); L_DF0I=$(lnum "${SL}" 'am_disk_io_insert\(&g_disk_io, m\)'); L_DF0L=$(lnum "${SL}" 'am_disk_io_load\(&g_disk_io, ')
HB=$(printf '%s\n' "${PON}" | awk '/^#ifdef AMINDS_BOARD_HASH/ {p=1} p {print} p && /^#else/ {exit}')
L_HI=$(lnum "${HB}" 'st = am_disk_io_insert\('); L_HOK=$(lnum "${HB}" 'if \(st == AM_OK\) \{'); L_HF=$(lnum "${HB}" 'am_inrec_bm_format_unit\(')
N_HF=$(printf '%s\n' "${MC}" | grep -c 'am_inrec_bm_format_unit(' || true)
L_XU=$(lnum "${RUN}" 'am_machine_disk_insert_unit\(&s->m, \(unsigned\)\(i \+ 1\), &s->xmedium\[i\]\[0\]\)')
ok10x=1
for v in "${L_FIRSTP}" "${L_DF0I}" "${L_DF0L}" "${L_HI}" "${L_HOK}" "${L_HF}" "${L_XU}"; do [ -z "$v" ] && ok10x=0; done
if [ "${ok10x}" -eq 1 ]; then
    { [ "${N_XINS}" -eq 2 ] && [ "${N_PCALL}" -eq 3 ] && [ "${N_PCALL_SL}" -eq 3 ] && [ "${L_DF0L}" -lt "${L_FIRSTP}" ] && [ "${L_HI}" -lt "${L_HOK}" ] \
      && [ "${L_HOK}" -lt "${L_HF}" ] && [ "${N_HF}" -eq 1 ] && [ "${L_XI}" -lt "${L_XU}" ] && [ "${L_XU}" -lt "${L_XK}" ]; } || ok10x=0
fi
if [ "${ok10x}" -eq 1 ]; then
    pass "(10) [R0571] the DF1-DF3 power-on inserts lie after DF0's load in ks_storage_load and so before the model inits, the [BM] df<K> line only inside the insert's success test, and refexport_xd's DF1-DF3 inserts after DF0's and before its model inits"
else
    fail "(10) [R0571] XD: inserts in ks_xd_poweron=${N_XINS} (want 2), its calls ${N_PCALL}/${N_PCALL_SL} in ks_storage_load (want 3/3), DF0 load='${L_DF0L}' < first call='${L_FIRSTP}'; hash branch insert='${L_HI}' < success test='${L_HOK}' < format='${L_HF}' (format calls ${N_HF}, want 1); exporter DF0 insert='${L_XI}' < DF1-3 insert='${L_XU}' < kbd='${L_XK}'"
fi

# --- (11) no floating point in the published state's code ----------------------------
F11=""
for f in "${ROOT}"/src/machine/*.c "${ROOT}"/src/machine/*.h "${REC}" "${RECH}"; do
    [ -f "$f" ] || continue
    c=$(strip "$f" | grep -cwE 'float|double' || true)
    [ "$c" -ne 0 ] && F11="${F11} ${f#${ROOT}/}(${c})"
done
if [ -z "${F11}" ]; then
    pass "(11) no float or double outside comments in src/machine or in the shared record unit (Manifest v2.1 Sec 17.8)"
else
    fail "(11) floating point in:${F11}"
fi

# --- (12) R0542 (ADR-0081 D8.4): the [BF] tap ---------------------------------------
FB="${ROOT}/src/hal/rpi4/am_fb_rpi4.c"
FBC=$(strip "${FB}")
T12=""
for fn in bh_frame_row bh_frame_end; do
    B12=$(fbody "${BC}" "^void ${fn}\\(")
    [ -n "${B12}" ] || { T12="${T12} ${fn} not found;"; continue; }
    CALLS=$(printf '%s\n' "${B12}" | sed 1d | grep -oE '[A-Za-z_][A-Za-z0-9_]*[[:space:]]*\(' | sed 's/[[:space:](]//g' | grep -vxE 'if|while|for|sizeof|return' | sort -u | tr '\n' ' ')
    case "${fn}" in
        bh_frame_row) [ "${CALLS}" = "am_inrec_fnv " ] || T12="${T12} bh_frame_row calls [${CALLS}] (want only am_inrec_fnv);";;
        bh_frame_end) [ -z "${CALLS}" ] && printf '%s\n' "${B12}" | grep -q 'g_bf_flag = 1;' || T12="${T12} bh_frame_end calls [${CALLS}] or sets no flag;";;
    esac
    printf '%s\n' "${B12}" | grep -qE 'uart0_|bh_append|put_line' && T12="${T12} ${fn} prints;"
done
AWKG='/^[[:space:]]*#[[:space:]]*if/ {d++; c[d]=($0 ~ /#[[:space:]]*ifdef[[:space:]]+AM_CORES_FRAME_HASH/)} /^[[:space:]]*#[[:space:]]*endif/ {d--} {g=0; for (i=1;i<=d;i++) if (c[i]) g=1}'
FOL=$(sed -n '/^static void fb_on_line(void \*ctx, const am_display_line_t \*line)$/,/^}/p' "${FB}" | sed -e 's://.*$::' | perl -0777 -pe 's{/\*.*?\*/}{}gs')
FIRST=$(printf '%s\n' "${FOL}" | awk 'NR > 2 && !/^[[:space:]]*$/ && !/^[[:space:]]*(volatile[[:space:]]+)?(uint8_t|uint32_t|uintptr_t|unsigned|am_fb_rpi4_t)[[:space:]].*;[[:space:]]*$/ {print; exit}')   # the first line after the declarations
TAP=$(printf '%s\n' "${FOL}" | awk "${AWKG}"' /bh_frame_row\(line->vpos, line->units, line->flags, line->colour\);/ {print g; exit}')
[ "$(printf '%s' "${FIRST}" | tr -d '[:space:]')" = "#ifdefAM_CORES_FRAME_HASH" ] || T12="${T12} fb_on_line's first statement is not the AM_CORES_FRAME_HASH tap ('${FIRST}');"
[ "${TAP}" = "1" ] || T12="${T12} the tap is not under AM_CORES_FRAME_HASH;"
FOF=$(sed -n '/^static void fb_on_frame(void \*ctx)$/,/^}/p' "${FB}")
printf '%s\n' "${FOF}" | awk "${AWKG}"' /bh_frame_end\(\);/ {print g; exit}' | grep -qx 1 || T12="${T12} fb_on_frame does not call bh_frame_end under AM_CORES_FRAME_HASH;"
EM=$(printf '%s\n' "${GC}" | awk "${AWKG}"' /if \(bh_frame_pending\(\)\) \{/ {p=g} /bh_frame_emit\(\);/ {print p g; exit}')
[ "${EM}" = "11" ] || T12="${T12} the stage's bh_frame_pending/bh_frame_emit are not under AM_CORES_FRAME_HASH;"
SE=$(printf '%s\n' "${GC}" | awk '/am_status_t st = am_machine_step\(m\);/ {s=NR} s && /bh_frame_emit\(\);/ {print NR - s; exit}')
[ -n "${SE}" ] && [ "${SE}" -lt 40 ] || T12="${T12} bh_frame_emit is not right after am_machine_step (${SE:-none} lines);"
if [ -z "${T12}" ]; then
    pass "(12) R0542 (ADR-0081 D8.4): bh_frame_row calls only the hash and bh_frame_end only sets the flag, neither prints; fb_on_line's first statement is the AM_CORES_FRAME_HASH tap and fb_on_frame calls bh_frame_end under it; the stage emits [BF] right after am_machine_step, under it"
else
    fail "(12) the [BF] tap:${T12}"
fi

if [ "${FAIL}" -eq 0 ]; then
    pass "the hash image's loop, sink, buffer and build are wired as test_board_method models them"
fi
exit "${FAIL}"
