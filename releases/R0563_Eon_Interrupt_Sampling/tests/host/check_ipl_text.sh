#!/usr/bin/env bash
# R0563 (ADR-0023 Amendment A2; spec_rev2 section 5 "Text check" and section 2.7, G2 N-4) - THE RULE'S TEXT IN BOTH TREES, as R0530's
# check_level_latch_text.sh. Comment-blind where it reads code (gcc -fpreprocessed -dD -E strips comments; an empty strip fails).
#   (1) both trees define the same ipl_level_of, ipl_note_write, am_chipset_ipl_at and am_chipset_ipl_polled (function bodies equal,
#       whitespace-normalised) and the same constant AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u;
#   (2) the three note sites, and only they: ipl_note_write is called exactly three times in each am_chipset.c - INTREQ and INTENA at the
#       SET/CLR tail (after the PORTS/EXTER re-assert, before derive_ipl) and once in the AUDxDAT entry;
#   (3) am_chipset_tick stamps ipl_clock = timing->cck once, before the first engine; nothing else assigns ipl_clock but the reset;
#   (4) the poll: am_machine.c calls am_chipset_ipl_at exactly once and am_chipset_ipl_polled exactly once, the read BEFORE the record
#       (M14), with the sample of D-A2.2; am_chipset_ipl is no longer called in am_machine.c; the poll's comment names A2 and CC-41;
#   (5) the step-end stamp: cpu_req_end is assigned exactly twice in am_machine.c, each immediately after am_bus_instruction_boundary;
#       am_bus.c assigns cpu_req_cck once in am_bus_cpu_cycle (after settle_debt, before the eligibility loop) and zeroes both in am_bus_reset;
#   (6) N-4: in am_machine.c the only am_bus_elapse call is the stopped branch's, and between each stamp and its return nothing is called.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
strip() { gcc -fpreprocessed -dD -E -P -x c "$1" 2>/dev/null | grep -v '^#'; }
body() {  # <file> <function name>: the function's comment-stripped body, whitespace collapsed
    strip "$1" | python3 -I -c '
import sys, re
t = sys.stdin.read(); name = sys.argv[1]
m = re.search(r"\b" + re.escape(name) + r"\s*\([^;{]*\)\s*\{", t)
if not m: sys.exit(1)
i = m.end(); d = 1
while d and i < len(t):
    d += {"{": 1, "}": -1}.get(t[i], 0); i += 1
print(re.sub(r"\s+", " ", t[m.start():i]))' "$2"
}
for T in "" reference/; do
    for f in src/machine/am_chipset.c src/machine/am_machine.c src/machine/am_bus.c; do
        [ -n "$(strip "$ROOT/$T$f")" ] || bad "the comment strip of $T$f is empty"
    done
done
# (1)
for fn in ipl_level_of ipl_note_write am_chipset_ipl_at am_chipset_ipl_polled; do
    a=$(body "$ROOT/src/machine/am_chipset.c" "$fn"); b=$(body "$ROOT/reference/src/machine/am_chipset.c" "$fn")
    if [ -n "$a" ] && [ "$a" = "$b" ]; then ok "(1) $fn: the same body in both trees"; else bad "(1) $fn differs between the trees or is absent"; fi
done
for T in "" reference/; do
    grep -q '^#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u$' "$ROOT/${T}include/aminds/am_chipset.h" \
        && ok "(1) ${T:-machine }include/aminds/am_chipset.h: AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u" || bad "(1) ${T}am_chipset.h lacks the constant L = 3u"
done
# (2), (3)
for T in "" reference/; do
    C=$(strip "$ROOT/${T}src/machine/am_chipset.c")
    n=$(echo "$C" | grep -c 'ipl_note_write(chipset,')
    [ "$n" = 3 ] && ok "(2) ${T:-machine }am_chipset.c: ipl_note_write is called at exactly three sites" || bad "(2) ${T}am_chipset.c: $n calls of ipl_note_write (want 3)"
    echo "$C" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
tail = re.search(r"AM_CHIPSET_INT_EXTER\); \} \} if \(reg == \(uint8_t\)AM_CHIPSET_CUSTOM_INTREQ\) \{ ipl_note_write\(chipset, wr_before, chipset->intena\); \} else if \(reg == \(uint8_t\)AM_CHIPSET_CUSTOM_INTENA\) \{ ipl_note_write\(chipset, chipset->intreq, wr_before\); \} derive_ipl\(chipset\); return AM_OK; \}", t)
aud = re.search(r"entered = aud_dat_write_event\(chipset, channel\); if \(entered\) \{ ipl_note_write\(chipset, \(uint16_t\)\(chipset->intreq & \(uint16_t\)~\(uint16_t\)\(AM_CHIPSET_INT_AUD0 << channel\)\), chipset->intena\); derive_ipl\(chipset\); \}", t)
store = re.search(r"wr_before = \*target; if \(\(value & AM_CHIPSET_INT_SETCLR\) != 0u\)", t)
sys.exit(0 if (tail and aud and store) else 1)' && ok "(2) ${T:-machine }am_chipset.c: the SET/CLR tail notes INTREQ and INTENA after the PORTS/EXTER re-assert and before derive_ipl; wr_before is read just before the store; the AUDxDAT entry notes its one bit" \
      || bad "(2) ${T}am_chipset.c: a note site is not in its specified place"
    n=$(echo "$C" | grep -c 'ipl_clock = ')
    s=$(echo "$C" | grep -c 'chipset->ipl_clock = timing->cck;')
    r=$(echo "$C" | grep -c 'chipset->ipl_clock = 0u;')
    [ "$n" = 2 ] && [ "$s" = 1 ] && [ "$r" = 1 ] && ok "(3) ${T:-machine }am_chipset.c: ipl_clock is stamped once in the tick and zeroed once in the reset, nowhere else" \
      || bad "(3) ${T}am_chipset.c: ipl_clock assignments $n (stamp $s, reset $r)"
    echo "$C" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
m = re.search(r"am_status_t am_chipset_tick\(.*?if \(!chipset->initialized\) \{ return AM_ERROR_NOT_INITIALIZED; \} chipset->ipl_clock = timing->cck;", t)
sys.exit(0 if m else 1)' && ok "(3) ${T:-machine }am_chipset_tick: the stamp is the first statement after the argument checks" || bad "(3) ${T}am_chipset_tick: the stamp is not first"
done
# (4), (5), (6)
for T in "" reference/; do
    M=$(strip "$ROOT/${T}src/machine/am_machine.c")
    B=$(strip "$ROOT/${T}src/machine/am_bus.c")
    na=$(echo "$M" | grep -c 'am_chipset_ipl_at('); np=$(echo "$M" | grep -c 'am_chipset_ipl_polled('); no=$(echo "$M" | grep -c 'am_chipset_ipl(')
    [ "$na" = 1 ] && [ "$np" = 1 ] && [ "$no" = 0 ] && ok "(4) ${T:-machine }am_machine.c: one am_chipset_ipl_at, one am_chipset_ipl_polled, no am_chipset_ipl" \
      || bad "(4) ${T}am_machine.c: ipl_at $na, polled $np, am_chipset_ipl $no"
    echo "$M" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
m = re.search(r"sample = \(machine->bus.cpu_req_end == machine->timing.cck\) \? machine->bus.cpu_req_cck : machine->timing.cck; status = am_chipset_ipl_at\(&machine->chipset, sample, &level\); if \(status != AM_OK\) \{ return status; \} status = am_chipset_ipl_polled\(&machine->chipset, machine->timing.cck\);", t)
sys.exit(0 if m else 1)' && ok "(4) ${T:-machine }the poll: the sample of D-A2.2, the READ, then the record (the order M14 breaks)" || bad "(4) ${T}the poll's sample, read and record are not as specified"
    grep -q "R0563 (ADR-0023 Amendment A2, convention CC-41)" "$ROOT/${T}src/machine/am_machine.c" && ok "(4) ${T:-machine }the poll's comment names A2 and CC-41" || bad "(4) ${T}the poll's comment does not name A2 and CC-41"
    ns=$(echo "$M" | grep -c 'machine->bus.cpu_req_end = machine->timing.cck;')
    echo "$M" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
k = re.findall(r"status = am_bus_instruction_boundary\(&machine->bus, machine->cpu.last_instruction_timing.n, &machine->memory\); machine->bus.cpu_req_end = machine->timing.cck; return status;", t)
sys.exit(0 if len(k) == 2 else 1)' && [ "$ns" = 2 ] && ok "(5)(6) ${T:-machine }am_machine.c: the stamp twice, each immediately after the boundary charge and immediately before the return (nothing between)" \
      || bad "(5)(6) ${T}am_machine.c: the step-end stamps are not as specified ($ns)"
    ne=$(echo "$M" | grep -c 'am_bus_elapse(')
    echo "$M" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
sys.exit(0 if re.search(r"if \(machine->cpu.stopped\) \{ return am_bus_elapse\(&machine->bus, 1u, &machine->memory\); \}", t) else 1)' && [ "$ne" = 1 ] \
      && ok "(6) ${T:-machine }am_machine.c: the only am_bus_elapse is the stopped branch's (N-4)" || bad "(6) ${T}am_machine.c: $ne am_bus_elapse calls, or not the stopped branch's"
    nr=$(echo "$B" | grep -c 'bus->cpu_req_cck = bus->timing->cck;'); nz=$(echo "$B" | grep -c 'bus->cpu_req_cck = 0u;'); ne2=$(echo "$B" | grep -c 'bus->cpu_req_end = 0u;'); nw=$(echo "$B" | grep -c 'cpu_req_end =')
    echo "$B" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
sys.exit(0 if re.search(r"am_status_t am_bus_cpu_cycle\(.*?status = settle_debt\(bus, storage\); if \(status != AM_OK\) \{ return status; \} bus->cpu_req_cck = bus->timing->cck;", t) else 1)' \
      && [ "$nr" = 1 ] && [ "$nz" = 1 ] && [ "$ne2" = 1 ] && [ "$nw" = 1 ] \
      && ok "(5) ${T:-machine }am_bus.c: cpu_req_cck recorded once, right after settle_debt in am_bus_cpu_cycle (before any wait); both zeroed in am_bus_reset; the bus never writes cpu_req_end otherwise" \
      || bad "(5) ${T}am_bus.c: the request CCK or the reset is not as specified (record $nr, zero $nz/$ne2, end writes $nw)"
done
if [ $fail = 0 ]; then echo "check_ipl_text: PASS"; else echo "check_ipl_text: FAIL"; fi
exit $fail
