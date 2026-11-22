#!/usr/bin/env bash
# R0563 (ADR-0023 Amendment A2; spec_rev2 section 5 "Text check" and section 2.7, G2 N-4) - THE RULE'S TEXT IN BOTH TREES, as R0530's
# check_level_latch_text.sh. Comment-blind where it reads code (gcc -fpreprocessed -dD -E strips comments; an empty strip fails).
# [REWRITTEN by R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"; spec_delta 3.4,
#  G2 C-1). A2's "the same functions in both trees" became, by his Q2 (a), "the same rule, not the same representation": the new machine
#  carries D-A3.1..D-A3.6 and the Frozen Reference keeps A2's text. What this script now holds:]
# [EXTENDED by R0563 Gate 3 on addendum D-A3.8 (A3.3) to Amendment A3 (RATIFIED by Francesco 2026-11-21, "a: ratifico (Recommended)"): the
#  new machine's derive_ipl is no longer A2's wrapper. It carries main's pre-A2 text, so the derivation has TWO texts in the new machine, and
#  item (7) below is the FOURTH declared exception, beside the three of D-A3.2 and D-A3.3 in (1) (the merge test, the clock read, the store).
#  Until D-A3.8 this script did not read derive_ipl at all. 2026-11-21.]
#   (1) ipl_level_of and am_chipset_ipl_at have EQUAL bodies in both trees (whitespace-normalised); ipl_note_write and
#       am_chipset_ipl_polled are equal EXCEPT THE DECLARED LINES below, applied to the Reference's body as exact substitutions:
#         the merge test   "if (chipset->ipl_hold_until <= chipset->ipl_poll_cck) {"  ->  "if (chipset->ipl_hold_until == 0u) {"   (D-A3.2, I1)
#         the clock read   "chipset->ipl_hold_until = chipset->ipl_clock + L;"        ->  the attached clock's cck, or 0 standalone (D-A3.3)
#         the store        "chipset->ipl_poll_cck = poll_cck;"                        ->  deleted (D-A3.2)
#       and the constant AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u in both;
#   (2) the three note sites, and only they (both trees, unchanged from A2);
#   (3) the clock: the Reference's tick stamps ipl_clock = timing->cck once, first, and its reset zeroes it once (A2, kept); the new
#       machine has NO ipl_clock and NO ipl_poll_cck identifier anywhere in src/ or include/ (comment-blind), am_chipset_tick assigns no
#       ipl_ field at all, and am_chipset_attach_clock is called exactly once in src/, inside am_machine_init (the one wiring site);
#   (3b) THE POINTER'S SCOPE (G2 C-1): in src/ and include/, comment-blind, ipl_clock_src appears only in its declaration
#       (am_chipset.h), in am_chipset_attach_clock, in ipl_note_write (the declared clock read: a NULL test and ->cck, no other member
#       of struct am_timing) and in am_chipset_state_equal's offsetof and sizeof; the HASH-EXCLUSIONS table carries its row (raw text,
#       as check_hash_coverage.sh reads the table);
#   (4) the poll: the Reference keeps A2's form (the sample, the READ, then the record); the new machine's first statement after
#       cpu_word_cycles = 0u tests ipl_hold_until == 0u, the fast path is the eager level, and the slow path holds A2's sample, then
#       the read, then the retire, in that order (M14); one am_chipset_ipl_at, one am_chipset_ipl_polled, no am_chipset_ipl, in both;
#   (5) the step-end stamp and the request CCK (both trees, unchanged from A2);
#   (6) N-4: in am_machine.c the only am_bus_elapse call is the stopped branch's, and between each stamp and its return nothing is called;
#   (7) D-A3.8, the fourth declared exception: the Reference's derive_ipl body is exactly A2's wrapper (D-A3.7), and the new machine's
#       derive_ipl body equals ipl_level_of's (held equal in both trees by (1)) with exactly five WHOLE-STATEMENT substitutions, each of
#       which must occur EXACTLY ONCE in the body it is applied to, in the manner of declared() (the text compared starts at the function's
#       name, so S1 rewrites the signature):
#         S1 "ipl_level_of(uint16_t intreq, uint16_t intena) {"  ->  "derive_ipl(am_chipset_t *chipset) {"
#         S2 "if ((intena & AM_CHIPSET_INT_INTEN) == 0u) {"     ->  "if ((chipset->intena & AM_CHIPSET_INT_INTEN) == 0u) {"
#         S3 "return 0u;"                                        ->  "chipset->ipl = 0u; return;"
#         S4 "pending = (uint16_t)(intreq & intena & AM_CHIPSET_INTREQ_MASK);"
#                                                                ->  "pending = (uint16_t)(chipset->intreq & chipset->intena & AM_CHIPSET_INTREQ_MASK);"
#         S5 "return level;"                                     ->  "chipset->ipl = level;"
#       everything else (the declarations, the loop and its bound, the table lookup) equal character for character; and, comment-blind,
#       "static void derive_ipl(am_chipset_t *chipset)" occurs exactly once in the new machine's am_chipset.c (the return type lies outside
#       the compared text).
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
for fn in ipl_level_of am_chipset_ipl_at; do
    a=$(body "$ROOT/src/machine/am_chipset.c" "$fn"); b=$(body "$ROOT/reference/src/machine/am_chipset.c" "$fn")
    if [ -n "$a" ] && [ "$a" = "$b" ]; then ok "(1) $fn: the same body in both trees"; else bad "(1) $fn differs between the trees or is absent"; fi
done
declared() {  # <function name>: the Reference's body with the declared A3 lines applied, exactly once each
    body "$ROOT/reference/src/machine/am_chipset.c" "$1" | python3 -I -c '
import sys
t = sys.stdin.read().rstrip("\n"); fn = sys.argv[1]
subs = {
  "ipl_note_write": [
    ("if (chipset->ipl_hold_until <= chipset->ipl_poll_cck) {", "if (chipset->ipl_hold_until == 0u) {"),
    ("chipset->ipl_hold_until = chipset->ipl_clock + AM_CHIPSET_IPL_WRITE_LATENCY_CCK;",
     "chipset->ipl_hold_until = ((chipset->ipl_clock_src != NULL) ? chipset->ipl_clock_src->cck : 0u) + AM_CHIPSET_IPL_WRITE_LATENCY_CCK;"),
  ],
  "am_chipset_ipl_polled": [
    ("chipset->ipl_poll_cck = poll_cck; ", ""),
  ],
}[fn]
for old, new in subs:
    if t.count(old) != 1: sys.exit(1)
    t = t.replace(old, new)
print(t)' "$1"
}
for fn in ipl_note_write am_chipset_ipl_polled; do
    a=$(body "$ROOT/src/machine/am_chipset.c" "$fn"); b=$(declared "$fn")
    if [ -n "$a" ] && [ -n "$b" ] && [ "$a" = "$b" ]; then ok "(1) $fn: the new machine's body is the Reference's with exactly the declared A3 lines (D-A3.2, D-A3.3)"
    else bad "(1) $fn: the new machine's body is not the Reference's plus the declared lines (or a declared line is absent from the Reference)"; fi
done
for T in "" reference/; do
    grep -q '^#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u$' "$ROOT/${T}include/aminds/am_chipset.h" \
        && ok "(1) ${T:-machine }include/aminds/am_chipset.h: AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u" || bad "(1) ${T}am_chipset.h lacks the constant L = 3u"
done
# (2)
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
done
# (3) the Reference: A2's clock copy, kept (D-A3.7)
C=$(strip "$ROOT/reference/src/machine/am_chipset.c")
n=$(echo "$C" | grep -c 'ipl_clock = ')
s=$(echo "$C" | grep -c 'chipset->ipl_clock = timing->cck;')
r=$(echo "$C" | grep -c 'chipset->ipl_clock = 0u;')
[ "$n" = 2 ] && [ "$s" = 1 ] && [ "$r" = 1 ] && ok "(3) reference/am_chipset.c: ipl_clock is stamped once in the tick and zeroed once in the reset, nowhere else (A2, kept)" \
  || bad "(3) reference/am_chipset.c: ipl_clock assignments $n (stamp $s, reset $r)"
echo "$C" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
m = re.search(r"am_status_t am_chipset_tick\(.*?if \(!chipset->initialized\) \{ return AM_ERROR_NOT_INITIALIZED; \} chipset->ipl_clock = timing->cck;", t)
sys.exit(0 if m else 1)' && ok "(3) reference/am_chipset_tick: the stamp is the first statement after the argument checks (A2, kept)" || bad "(3) reference/am_chipset_tick: the stamp is not first"
for id in ipl_clock ipl_poll_cck; do
    k=$(cat "$ROOT/reference/src/machine/am_chipset.c" "$ROOT/reference/include/aminds/am_chipset.h" | gcc -fpreprocessed -dD -E -P -x c - 2>/dev/null | grep -cE "\\b${id}\\b")
    [ "$k" -gt 0 ] && ok "(3) the Reference still carries ${id} ($k lines, comment-blind; D-A3.7)" || bad "(3) the Reference lost ${id}"
done
# (3) the new machine: no clock copy, no poll CCK, a tick that writes no window field, one attach at the wiring site
NEWALL=$(find "$ROOT/src" "$ROOT/include" -type f \( -name '*.c' -o -name '*.h' \) | sort)
for id in ipl_clock ipl_poll_cck; do
    hits=$(for f in $NEWALL; do strip "$f" | grep -nE "\\b${id}\\b" | sed "s|^|${f#$ROOT/}:|"; done)
    [ -z "$hits" ] && ok "(3) the new machine: no ${id} identifier in src/ or include/ (comment-blind; D-A3.2, D-A3.3)" \
      || bad "(3) the new machine still names ${id}: $(echo "$hits" | head -3 | tr '\n' ' ')"
done
tb=$(body "$ROOT/src/machine/am_chipset.c" am_chipset_tick)
if [ -n "$tb" ] && ! echo "$tb" | grep -qE -- '->ipl_[A-Za-z0-9_]+ *(=[^=]|\+=|-=|\|=|&=)'; then ok "(3) the new machine: am_chipset_tick assigns no ipl_ field (no per-CCK store; D-A3.3)"
else bad "(3) the new machine: am_chipset_tick assigns an ipl_ field (or its body is absent)"; fi
na=$(for f in $NEWALL; do strip "$f" | grep -o 'am_chipset_attach_clock(' ; done | wc -l)
nd=$(strip "$ROOT/src/machine/am_chipset.c" | grep -c 'am_status_t am_chipset_attach_clock(')
nh=$(strip "$ROOT/include/aminds/am_chipset.h" | grep -c 'am_status_t am_chipset_attach_clock(')
# the one wiring site: am_machine_init is a one-line delegation to am_machine_init_with_profile, whose body is the wiring site's text
mi=$(body "$ROOT/src/machine/am_machine.c" am_machine_init_with_profile | grep -o 'am_chipset_attach_clock(&machine->chipset, &machine->timing)' | wc -l)
md=$(body "$ROOT/src/machine/am_machine.c" am_machine_init | grep -c 'return am_machine_init_with_profile(machine, &am_machine_profile_a500_pal);')
[ "$na" = 3 ] && [ "$nd" = 1 ] && [ "$nh" = 1 ] && [ "$mi" = 1 ] && [ "$md" = 1 ] \
  && ok "(3) the wiring: am_chipset_attach_clock is declared once, defined once and called exactly once in src/, inside am_machine_init (its body, am_machine_init_with_profile), with the machine's own timing" \
  || bad "(3) the wiring: am_chipset_attach_clock occurrences $na (definition $nd, declaration $nh, calls in am_machine_init_with_profile $mi, am_machine_init delegating $md; want 3, 1, 1, 1, 1)"
# (3b) the pointer's scope (G2 C-1)
python3 -I - "$ROOT" <<'PY' && ok "(3b) the pointer's scope: ipl_clock_src only in its declaration, am_chipset_attach_clock, ipl_note_write's declared clock read (->cck only) and am_chipset_state_equal's offsetof and sizeof; no other member of struct am_timing is read through it" || bad "(3b) the pointer's scope is wider than A3 allows (G2 C-1)"
import sys, os, re, subprocess
root = sys.argv[1]
def strip(p):
    return subprocess.run(["gcc", "-fpreprocessed", "-dD", "-E", "-P", "-x", "c", p], capture_output=True, text=True).stdout
def funcs(t):   # (name, start, end) of every top-level function body
    out = []
    for m in re.finditer(r"\b([A-Za-z_]\w*)\s*\([^;{}()]*(?:\([^()]*\)[^;{}()]*)*\)\s*\{", t):
        i = m.end(); d = 1
        while d and i < len(t):
            d += {"{": 1, "}": -1}.get(t[i], 0); i += 1
        if m.group(1) not in ("if", "for", "while", "switch", "return", "sizeof", "else"):
            out.append((m.group(1), m.start(), i))
    return out
allowed = {("src/machine/am_chipset.c", "am_chipset_attach_clock"): 1, ("src/machine/am_chipset.c", "ipl_note_write"): 2,
           ("src/machine/am_machine.c", "am_chipset_state_equal"): 2}
seen = {}; bad = []
for d in ("src", "include"):
    for dp, _, fs in os.walk(os.path.join(root, d)):
        for f in fs:
            if not f.endswith((".c", ".h")): continue
            p = os.path.join(dp, f); rel = os.path.relpath(p, root); t = strip(p)
            fn = funcs(t)
            for m in re.finditer(r"\bipl_clock_src\b", t):
                owner = None
                for name, a, b in fn:   # the outermost function containing it
                    if a <= m.start() < b:
                        owner = name; break
                key = (rel, owner)
                if rel == "include/aminds/am_chipset.h" and owner is None:
                    line = t[t.rfind("\n", 0, m.start()) + 1:t.find("\n", m.start())]
                    if re.fullmatch(r"\s*const struct am_timing \*ipl_clock_src;\s*", line):
                        seen[("decl", None)] = seen.get(("decl", None), 0) + 1; continue
                seen[key] = seen.get(key, 0) + 1
                if key not in allowed: bad.append(f"{rel}:{owner}")
            for m in re.finditer(r"ipl_clock_src\s*->\s*(\w+)", t):
                if m.group(1) != "cck": bad.append(f"{rel}: ipl_clock_src->{m.group(1)}")
if seen.get(("decl", None)) != 1: bad.append("the declaration (want exactly one)")
for k, v in allowed.items():
    if seen.get(k) != v: bad.append(f"{k[0]}:{k[1]} has {seen.get(k, 0)} (want {v})")
ne = subprocess.run(["gcc", "-fpreprocessed", "-dD", "-E", "-P", "-x", "c", os.path.join(root, "src/machine/am_machine.c")], capture_output=True, text=True).stdout
if not re.search(r"offsetof\(am_chipset_t, ipl_clock_src\)", ne) or not re.search(r"sizeof\(a->ipl_clock_src\)", ne): bad.append("am_chipset_state_equal's offsetof/sizeof")
if not re.search(r"chipset->ipl_clock_src = timing;", strip(os.path.join(root, "src/machine/am_chipset.c"))): bad.append("am_chipset_attach_clock does not store its argument")
if bad: print("   ", "; ".join(bad)); sys.exit(1)
PY
hx=$(grep -c '^ \*   am_chipset_t\.ipl_clock_src - host pointer (wiring)$' "$ROOT/src/machine/am_machine.c")
[ "$hx" = 1 ] && ok "(3b) the HASH-EXCLUSIONS table names am_chipset_t.ipl_clock_src once, as a host pointer (wiring) (raw text; D-A3.6)" || bad "(3b) the HASH-EXCLUSIONS row for ipl_clock_src occurs $hx times (want 1)"
# (4), (5), (6)
for T in "" reference/; do
    M=$(strip "$ROOT/${T}src/machine/am_machine.c")
    B=$(strip "$ROOT/${T}src/machine/am_bus.c")
    na=$(echo "$M" | grep -c 'am_chipset_ipl_at('); np=$(echo "$M" | grep -c 'am_chipset_ipl_polled('); no=$(echo "$M" | grep -c 'am_chipset_ipl(')
    [ "$na" = 1 ] && [ "$np" = 1 ] && [ "$no" = 0 ] && ok "(4) ${T:-machine }am_machine.c: one am_chipset_ipl_at, one am_chipset_ipl_polled, no am_chipset_ipl" \
      || bad "(4) ${T}am_machine.c: ipl_at $na, polled $np, am_chipset_ipl $no"
    if [ -n "$T" ]; then
    echo "$M" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
m = re.search(r"sample = \(machine->bus.cpu_req_end == machine->timing.cck\) \? machine->bus.cpu_req_cck : machine->timing.cck; status = am_chipset_ipl_at\(&machine->chipset, sample, &level\); if \(status != AM_OK\) \{ return status; \} status = am_chipset_ipl_polled\(&machine->chipset, machine->timing.cck\);", t)
sys.exit(0 if m else 1)' && ok "(4) reference/ the poll: the sample of D-A2.2, the READ, then the record (A2's form, kept; the order M14 breaks)" || bad "(4) reference/ the poll's sample, read and record are not as specified"
    else
    echo "$M" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
# [R0565 (ADR-0087 D4, RATIFIED 2026-11-22): amended where it lives - the trace entry, clause (1b), now sits immediately after the
#  zeroing and before the poll; it is removed (exactly once) before the shape of the poll is matched. Was: the poll directly after the zeroing.]
t, ntr = re.subn(r"if \(machine->cpu.trace_pending\) \{ status = am_cpu_take_trace\(&machine->cpu, &machine->memory\); if \(status != AM_OK\) \{ settle_status = am_bus_settle\(&machine->bus, &machine->memory\); if \(settle_status != AM_OK\) \{ return settle_status; \} return status; \} status = am_bus_instruction_boundary\(&machine->bus, machine->cpu.last_instruction_timing.n, &machine->memory\); machine->bus.cpu_req_end = machine->timing.cck; return status; \} ", "", t)
if ntr != 1:
    sys.exit(1)
m = re.search(r"machine->bus.cpu_word_cycles = 0u; if \(machine->chipset.ipl_hold_until == 0u\) \{ level = machine->chipset.ipl; \} else \{ sample = \(machine->bus.cpu_req_end == machine->timing.cck\) \? machine->bus.cpu_req_cck : machine->timing.cck; status = am_chipset_ipl_at\(&machine->chipset, sample, &level\); if \(status != AM_OK\) \{ return status; \} status = am_chipset_ipl_polled\(&machine->chipset, machine->timing.cck\); if \(status != AM_OK\) \{ return status; \} \}", t)
sys.exit(0 if m else 1)' && ok "(4) machine the poll (D-A3.4): first after cpu_word_cycles = 0u, the test ipl_hold_until == 0u; the fast path is the eager level; the slow path is A2's sample, the READ, then the retire (M14)" || bad "(4) machine the poll is not A3's shape"
    fi
    grep -q "R0563 (ADR-0023 Amendment A2, convention CC-41)" "$ROOT/${T}src/machine/am_machine.c" && ok "(4) ${T:-machine }the poll's comment names A2 and CC-41" || bad "(4) ${T}the poll's comment does not name A2 and CC-41"
    [ -z "$T" ] && { grep -q "ADR-0023 Amendment A3" "$ROOT/src/machine/am_machine.c" && ok "(4) machine the poll's comment names A3" || bad "(4) machine the poll's comment does not name A3"; }
    ns=$(echo "$M" | grep -c 'machine->bus.cpu_req_end = machine->timing.cck;')
    echo "$M" | python3 -I -c '
import sys, re
t = re.sub(r"\s+", " ", sys.stdin.read())
k = re.findall(r"status = am_bus_instruction_boundary\(&machine->bus, machine->cpu.last_instruction_timing.n, &machine->memory\); machine->bus.cpu_req_end = machine->timing.cck; return status;", t)
sys.exit(0 if len(k) == 3 else 1)' && [ "$ns" = 3 ] && ok "(5)(6) ${T:-machine }am_machine.c: the stamp three times (R0565 ADR-0087 D4/D5 adds the trace step's; was twice), each immediately after the boundary charge and immediately before the return (nothing between)" \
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
# (7) D-A3.8: the derivation's second text
rd=$(body "$ROOT/reference/src/machine/am_chipset.c" derive_ipl)
[ "$rd" = 'derive_ipl(am_chipset_t *chipset) { chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena); }' ] \
  && ok "(7) reference/ derive_ipl is A2's one-line wrapper over ipl_level_of, exactly (D-A3.7)" || bad "(7) reference/ derive_ipl is not A2's wrapper: ${rd:-absent}"
lv=$(body "$ROOT/src/machine/am_chipset.c" ipl_level_of); dv=$(body "$ROOT/src/machine/am_chipset.c" derive_ipl)
exp=$(printf '%s' "$lv" | python3 -I -c '
import sys
t = sys.stdin.read().rstrip("\n")
subs = [   # D-A3.8 (A3.3) item 3: S1-S5, each a whole statement (S1 the signature), each exactly once
    ("ipl_level_of(uint16_t intreq, uint16_t intena) {", "derive_ipl(am_chipset_t *chipset) {"),
    ("if ((intena & AM_CHIPSET_INT_INTEN) == 0u) {", "if ((chipset->intena & AM_CHIPSET_INT_INTEN) == 0u) {"),
    ("return 0u;", "chipset->ipl = 0u; return;"),
    ("pending = (uint16_t)(intreq & intena & AM_CHIPSET_INTREQ_MASK);",
     "pending = (uint16_t)(chipset->intreq & chipset->intena & AM_CHIPSET_INTREQ_MASK);"),
    ("return level;", "chipset->ipl = level;"),
]
for k, (old, new) in enumerate(subs, 1):
    if t.count(old) != 1:
        print("S%d occurs %d times in ipl_level_of" % (k, t.count(old)), file=sys.stderr); sys.exit(1)
    t = t.replace(old, new)
print(t)') || bad "(7) a declared substitution S1-S5 does not occur exactly once in ipl_level_of's body"
if [ -n "$lv" ] && [ -n "$dv" ] && [ -n "$exp" ] && [ "$exp" = "$dv" ]; then
    ok "(7) the new machine's derive_ipl is ipl_level_of's body with exactly the five declared statement substitutions S1-S5 (D-A3.8, the fourth exception)"
else bad "(7) the new machine's derive_ipl is not ipl_level_of's body with exactly S1-S5 (D-A3.8)"; fi
ns=$(strip "$ROOT/src/machine/am_chipset.c" | grep -c 'static void derive_ipl(am_chipset_t \*chipset)')
[ "$ns" = 1 ] && ok "(7) the new machine: static void derive_ipl(am_chipset_t *chipset) occurs exactly once in am_chipset.c (comment-blind)" \
  || bad "(7) the new machine: the derive_ipl signature occurs $ns times (want 1)"
if [ $fail = 0 ]; then echo "check_ipl_text: PASS"; else echo "check_ipl_text: FAIL"; fi
exit $fail
