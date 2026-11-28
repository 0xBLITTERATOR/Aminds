#!/bin/bash
# gen_usbk_filter.sh <test_dm_filter.c> <out.inc> - R0573 T-WIRE (KB-14.1): R0564's T-FILTER harness with ITS FOUR SINK CALLS replaced by
# the wire: an event of the hand is encoded as a 5-byte frame (am_pkt_encode, a running SEQ), written into the ring (kbw) and read back by the REAL
# kbd_input_poll (the wire body), whose real bridge, sinks, menu and port are the ones the harness then judges (ADR-0086 D2.9's technique; R0529's
# and R0564's own extract_menu_driver.sh are the precedent for a build-time rewrite). Each rewrite is asserted to match exactly once; the harness
# is otherwise untouched, and its g_filter == 0 path (the unfiltered reference of P1) is unchanged.
set -eu
in="$1"; out="$2"
cp "$in" "$out"
rep() {   # rep <literal old> <literal new>
    local n
    n=$(grep -cF -- "$1" "$out" || true)
    if [ "$n" != "1" ]; then echo "gen_usbk_filter.sh: '$1' matches $n lines in $in (want exactly 1)" >&2; exit 1; fi
    python3 -I - "$out" "$1" "$2" <<'PY'
import sys
p, a, b = sys.argv[1:4]
s = open(p).read()
open(p, 'w').write(s.replace(a, b, 1))
PY
}
rep '    sink_event(e);' '    wf_key(e);'
rep 'e.arg = a; sink_pointing(e); poll_step(); }' 'e.arg = a; wf_ptr(e); poll_step(); }'
rep 'static void wire_host(void) { sink_host(AM_PKT_HOST_MENU); poll_step(); }' 'static void wire_host(void) { wf_host(AM_PKT_HOST_MENU); poll_step(); }'
rep 'static void wire_reset(void) { sink_reset(); poll_step(); }' 'static void wire_reset(void) { wf_reset(); poll_step(); }'
rep 'static void poll_step(void) { if (g_filter) am_disk_menu_host_step(&g_menu, &g_port); }' 'static void poll_step(void) { if (g_filter) kbd_input_poll(); }'
rep '    am_disk_menu_init(&g_menu);' '    am_disk_menu_init(&g_menu); wf_session_start();'
