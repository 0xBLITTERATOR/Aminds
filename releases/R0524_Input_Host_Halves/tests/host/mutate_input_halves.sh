#!/usr/bin/env bash
#
# R0524 (ADR-0068 Amendment A1, specs/input_halves.md Sec 7, T4) - THE
# DIFFERENTIAL'S SENSITIVITY. test_input_halves T1 is built against three
# scratch variants of the NEW port and must report divergences on each; the
# unmutated copy must pass first (the scratch build route itself is proved).
#
#   V1  `recovering` cleared at the first take instead of at the end of the
#       queue (D4: "the flag cleared first" means at the end of the queue,
#       before the first recovery event): a push from a callback during the
#       queue's events finds the queue reopened.
#   V2  `down` snapshotted and cleared at the first take instead of per BREAK
#       (the recovery's BREAK scan then reads a snapshot): a callback's push
#       during the queue's events or the recovery meets a different `down`.
#   V3  the queue's length re-read at every call instead of fixed at the first
#       (D3: "the events in the queue when the boundary starts"): a callback's
#       push is then dispatched in the same boundary.
#
# An anchor that is not found is an ERROR of the runner, never a pass. The
# repository is never modified (a temporary directory, deleted on exit).
# Usage:  bash mutate_input_halves.sh <repo-root> <build-dir>
# Exit 0 iff the control passed and every variant diverged.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
BUILD="$(cd "${2:?build dir}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0524_t4.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
HOST="${ROOT}/releases/R0524_Input_Host_Halves/tests/host"
LIB="${BUILD}/libaminds_machine.a"
[ -f "${LIB}" ] || { echo "ERROR: ${LIB} not found (build the aminds_machine target first)"; exit 2; }
CC="${CC:-cc}"
FLAGS="-O3 -DNDEBUG -Wall -Wextra -Werror"
SHA="$(sha256sum "${HOST}/ref/am_input_port_head.c" | cut -d' ' -f1)"
BAD=0

# build the reference once
"${CC}" ${FLAGS} -I "${ROOT}/include" \
    -Dam_input_port_init=head_init -Dam_input_port_push_key=head_push_key -Dam_input_port_push_reset=head_push_reset \
    -Dam_input_port_push_pointing=head_push_pointing -Dam_input_port_boundary=head_boundary \
    -c "${HOST}/ref/am_input_port_head.c" -o "${WORK}/ref.o" || { echo "ERROR: the reference does not build"; exit 2; }

# edit <file> <old> <new>: literal, exactly once; an anchor not found is an error
edit() {
    OLD="$2" NEW="$3" perl -0777 -i -pe '
        my ($o, $n) = ($ENV{OLD}, $ENV{NEW});
        my $c = () = /\Q$o\E/g;
        die "ANCHOR NOT FOUND OR NOT UNIQUE ($c): $o\n" if $c != 1;
        s/\Q$o\E/$n/;' "$1" || { echo "ERROR: a mutation anchor did not match (runner error, not a pass)"; exit 2; }
}

fresh() {
    rm -rf "${WORK}/s"; mkdir -p "${WORK}/s/hal"
    cp "${ROOT}/src/hal/am_input_port.c" "${WORK}/s/hal/am_input_port.c"
}

# run <label> <expect: pass|diverge>
run() {
    local label="$1" want="$2" out rc div
    if ! "${CC}" ${FLAGS} -I "${WORK}/s" -I "${ROOT}/include" -DR0524_HEAD_PORT_SHA256="\"${SHA}\"" \
            "${HOST}/test_input_halves.c" "${WORK}/ref.o" "${LIB}" -lm -o "${WORK}/t4" 2> "${WORK}/cc.log"; then
        echo "  [ERROR] ${label}: the scratch build failed"; sed 's/^/        /' "${WORK}/cc.log" | head -20; BAD=1; return
    fi
    out="$("${WORK}/t4" 2>&1)"; rc=$?
    div="$(printf '%s\n' "${out}" | sed -n 's/.*divergent seeds \([0-9][0-9]*\).*/\1/p' | head -1)"
    if [ "${want}" = pass ]; then
        if [ "${rc}" -eq 0 ] && [ "${div:-x}" = 0 ]; then echo "  [AS EXPECTED] ${label}: T1 passes (0 divergent seeds)"; else echo "  [UNEXPECTED] ${label}: exit ${rc}, divergent seeds '${div}'"; BAD=1; fi
    else
        if [ "${rc}" -ne 0 ] && [ -n "${div}" ] && [ "${div}" -gt 0 ]; then echo "  [KILLED] ${label}: T1 reports ${div} divergent seeds of 400"; else echo "  [SURVIVED] ${label}: exit ${rc}, divergent seeds '${div}'"; BAD=1; fi
    fi
}

echo "=== R0524 T4: the differential's sensitivity (test_input_halves T1 against three variants of the new port) ==="

fresh
run "control - the unmutated port" pass

fresh
F="${WORK}/s/hal/am_input_port.c"
edit "$F" '    uint8_t  dev;    /* the DEV_STATUS scan'"'"'s next device */' '    uint8_t  dev;    /* the DEV_STATUS scan'"'"'s next device */
    uint8_t  rec;'
edit "$F" '        cur->n = port->count;
        cur->stage = TAKE_QUEUE;' '        cur->n = port->count;
        cur->rec = port->recovering;
        port->recovering = 0u;
        cur->stage = TAKE_QUEUE;'
edit "$F" '        if (!port->recovering) {
            cur->stage = TAKE_DONE;' '        if (!cur->rec) {
            cur->stage = TAKE_DONE;'
edit "$F" '        port->recovering = 0u;
        cur->stage = TAKE_DOWN;' '        cur->stage = TAKE_DOWN;'
run "V1 - the flag recovering cleared at the first take, not at the end of the queue" diverge

fresh
F="${WORK}/s/hal/am_input_port.c"
edit "$F" '    uint8_t  dev;    /* the DEV_STATUS scan'"'"'s next device */' '    uint8_t  dev;    /* the DEV_STATUS scan'"'"'s next device */
    uint8_t  dsnap[16];'
edit "$F" '        cur->n = port->count;
        cur->stage = TAKE_QUEUE;' '        cur->n = port->count;
        memcpy(cur->dsnap, port->down, sizeof cur->dsnap);
        memset(port->down, 0, sizeof port->down);
        cur->stage = TAKE_QUEUE;'
edit "$F" '            if (bit_get(port->down, code)) {
                bit_clr(port->down, code);' '            if (bit_get(cur->dsnap, code)) {'
run "V2 - down snapshotted and cleared at the first take, not per BREAK" diverge

fresh
F="${WORK}/s/hal/am_input_port.c"
edit "$F" '        if (cur->n > 0u) {' '        if (port->count > 0u) {'
run "V3 - the queue's length re-read at every call, not fixed at the first" diverge

if [ "${BAD}" -eq 0 ]; then echo "T4: the control passed and all three variants were killed"; else echo "T4: FAILED"; fi
exit "${BAD}"
