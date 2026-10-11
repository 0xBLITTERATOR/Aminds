#!/usr/bin/env bash
# R0540 (specs/reference_baseline.md sections 1 and 4.3 V1; ADR-0079 D7, RATIFIED by Francesco 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a
# tutti i gruppi, 256; Manifest: (a).") - THE STATUS-LINE GRAMMAR CHECKER of the Reference baseline sitting, used by V1.
#
# Two arms, told apart by the capture's FIRST banner ("=== Aminds IMAGE: <name> [<config>] ==="): r0540-bench-r is arm R, r0540-bench-f arm F.
#   R  the Reference HAL's status line, read from 40be259d's source (guest.c:941-1013, main.c:1894-2025) - section 1 of the specification,
#      every field present, each once, in order, each with its value pattern, the line matched WHOLE. Not yet observed on a capture: R-REF-LINE.
#   F  the shipped HAL's status line (main's guest.c, main.c, smp_rpi4.c; observed on R0539's F captures): the R fields in the same order, plus
#      ' pmu: ... w=a/b/c/d/e/f' or ' pmu=void' after gen=, ' smp=n/3 wk=x/y/z' (with R0535's latched WARNING texts) after it,
#      ' in_refused=' before kbd_packets= and ' pres_inline= pres_peak=a/b' after tx_max_fill=.
#   Both end in ' throttled=0x<8 hex> temp_mC=<N>' or ' health=query-failed' (section 1; V4, not this checker, refuses the second).
# Only the status lines with 30 <= t <= stop are checked (V1); the stop comes from the banner's disk= (State of the Art 180, Capricorn One 205,
# Wb13_1.adf 200) unless --stop is given. A rejected line is reported with the first field that does not match.
#
# Usage: bash check_reference_grammar.sh <capture> [--arm R|F] [--stop N]     exit 0 every checked line passes, 1 a line is rejected, 2 usage
#        bash check_reference_grammar.sh --keys R|F            the literal keys of the arm's grammar, one per line (the recipe greps the image)
#        bash check_reference_grammar.sh --absent-keys R|F     keys of the other arm's grammar alone, which the arm's image must not hold
# The last line of a capture check is always "checked=<N> rejected=<M> arm=<A> stop=<S>" (the rule script reads it: M = N > 0 is not damage).
set -u
[ $# -ge 1 ] || { echo "usage: $0 <capture> [--arm R|F] [--stop N] | --keys R|F | --absent-keys R|F"; exit 2; }
exec python3 -I - "$@" <<'PYEOF'
import re, sys

D = r"\d+"
COMMON_HEAD = [
    ("t", r"\[R0449 KS\] t=\d+s"), ("frame", r" frame=\d+"), ("pc", r" pc=\$[0-9A-F]{8}"), ("dmacon", r" dmacon=\$[0-9A-F]{4}"),
    ("bplcon0", r" bplcon0=\$[0-9A-F]{4}"), ("color00", r" color00=\$[0-9A-F]{4}"), ("ratio", r" ratio=\d+"), ("max_step_cck", r" max_step_cck=\d+"),
    ("dsk_overflows", r" dsk_overflows=\d+\+?"), ("dsk_underruns", r" dsk_underruns=\d+\+?"),
    ("dsk", r" dsk=m\d+c\d+s\d+d\d+a\d+l\$[0-9A-F]{4}"), ("chng", r" chng=\d+"), ("gen", r" gen=\d+"),
]
W1 = r" WARNING smp: core [123] fault esr=0x[0-9A-F]{8} elr=0x[0-9A-F]{16} far=0x[0-9A-F]{16} el=[0-9]+ vec=[0-9]+ benchmark=void"
W2 = r" WARNING smp: core [123] stack canary overwritten benchmark=void"
F_PMU_SMP = [
    ("pmu", r" (?:pmu: inst=\d+ cyc=\d+ brmis=\d+ brpred=\d+ l1d=\d+ ipc_x100=\d+ w=\d+(?:/\d+){5}|pmu=void)"),
    ("smp", r" smp=[0-3]/3 wk=(?:\d+|-)/(?:\d+|-)/(?:\d+|-)(?:%s)*(?:%s)*" % (W1, W2)),
]
MID = [
    ("fifo_empty_drains", r" fifo_empty_drains=\d+"), ("max_drain_gap_us", r" max_drain_gap_us=\d+"),
    ("vs", r" vs: (?:off|period_us=\d+ flips=\d+ resyncs=\d+ late=\d+ max_late_us=\d+ replaced=\d+ long_waits=\d+)"),
    ("aw: fields", r" aw: fields=\d+"), ("fill_min", r" fill_min=(?:\d+|none)"), ("rs_step", r" rs_step=(?:\d+\.\.\d+|none)"),
    ("lead_min_us", r" lead_min_us=(?:-\d+|\d+|none)"), ("aw late", r" late=\d+"),
    ("kbd_present", r" kbd_present=(?:true|false)"), ("kbd_bad_sync", r" kbd_bad_sync=\d+"), ("kbd_bad_frame", r" kbd_bad_frame=\d+"),
    ("kbd_seq_gaps", r" kbd_seq_gaps=\d+"), ("uart_rx_overruns", r" uart_rx_overruns=\d+"),
]
F_IN = [("in_refused", r" in_refused=\d+")]
TAIL = [
    ("kbd_packets", r" kbd_packets=\d+"), ("wt_commits", r" wt_commits=\d+"), ("wt_sectors", r" wt_sectors=\d+"), ("wt_failures", r" wt_failures=\d+"),
    ("wt_max_stop_us", r" wt_max_stop_us=\d+"), ("wt_first_stop_us", r" wt_first_stop_us=\d+"), ("wt_last_stop_us", r" wt_last_stop_us=\d+"),
    ("wt_long_stops", r" wt_long_stops=\d+"), ("tx_stalls", r" tx_stalls=\d+"), ("tx_max_fill", r" tx_max_fill=\d+"),
]
F_PRES = [("pres_inline", r" pres_inline=\d+"), ("pres_peak", r" pres_peak=\d+/\d+")]
END = [("throttled", r" (?:throttled=0x[0-9A-F]{8} temp_mC=\d+|health=query-failed)")]
PIECES = {
    "R": COMMON_HEAD + MID + TAIL + END,
    "F": COMMON_HEAD + F_PMU_SMP + MID + F_IN + TAIL + F_PRES + END,
}
# the literal keys (the strings the HAL prints with uart0_puts), for the image check of the recipe
KEYS_R = ["[R0449 KS] t=", "s frame=", " pc=$", " dmacon=$", " bplcon0=$", " color00=$", " ratio=", " max_step_cck=", " dsk_overflows=",
          " dsk_underruns=", " dsk=m", " chng=", " gen=", " fifo_empty_drains=", " max_drain_gap_us=", " vs: ", "period_us=", " flips=", " resyncs=",
          " max_late_us=", " replaced=", " long_waits=", " aw: fields=", " fill_min=", " rs_step=", " lead_min_us=", " late=", " kbd_present=",
          " kbd_bad_sync=", " kbd_bad_frame=", " kbd_seq_gaps=", " uart_rx_overruns=", " kbd_packets=", " wt_commits=", " wt_sectors=",
          " wt_failures=", " wt_max_stop_us=", " wt_first_stop_us=", " wt_last_stop_us=", " wt_long_stops=", " tx_stalls=", " tx_max_fill=",
          " throttled=0x", " temp_mC=", " health=query-failed"]
KEYS_F_ONLY = [" pmu: inst=", " cyc=", " brmis=", " brpred=", " l1d=", " ipc_x100=", " w=", " pmu=void", " smp=", "/3 wk=", " in_refused=",
               " pres_inline=", " pres_peak="]
ABSENT = {"R": [" pmu: inst=", " pmu=void", " ipc_x100=", "/3 wk=", " in_refused=", " pres_inline=", " pres_peak="], "F": []}
STOPS = (("State of the Art", 180), ("Capricorn One", 205), ("Wb13_1.adf", 200))
WARM = 30
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
ARMS = {"r0540-bench-r": "R", "r0540-bench-f": "F"}

a = sys.argv[1:]
if a[0] in ("--keys", "--absent-keys"):
    if len(a) != 2 or a[1] not in ("R", "F"):
        print("usage: --keys R|F | --absent-keys R|F"); sys.exit(2)
    keys = (KEYS_R + (KEYS_F_ONLY if a[1] == "F" else [])) if a[0] == "--keys" else ABSENT[a[1]]
    for k in keys:
        print(k)
    sys.exit(0)
path, arm, stop = a[0], None, None
i = 1
while i < len(a):
    if a[i] == "--arm" and i + 1 < len(a) and a[i + 1] in ("R", "F"):
        arm = a[i + 1]; i += 2
    elif a[i] == "--stop" and i + 1 < len(a) and a[i + 1].isdigit():
        stop = int(a[i + 1]); i += 2
    else:
        print("usage: <capture> [--arm R|F] [--stop N]"); sys.exit(2)
try:
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
except OSError as e:
    print("usage: cannot read %s: %s" % (path, e)); sys.exit(2)
lines = [l.rstrip("\r") for l in raw.split("\n")]
banner = next((BANNER.match(l) for l in lines if BANNER.match(l)), None)
if arm is None:
    arm = ARMS.get(banner.group(1)) if banner else None
if stop is None and banner:
    stop = next((s for k, s in STOPS if k in banner.group(2)), None)
if arm is None or stop is None:
    print("  [FAIL] grammar: no banner naming r0540-bench-r/-f with a known diskette (arm %s, stop %s)" % (arm, stop))
    print("checked=0 rejected=0 arm=%s stop=%s" % (arm, stop))
    sys.exit(1)
pieces = PIECES[arm]
full = re.compile("".join(p for _, p in pieces))


def first_bad(l):
    for j in range(1, len(pieces) + 1):
        if not re.match("".join(p for _, p in pieces[:j]), l):
            return pieces[j - 1][0]
    return "(after the last field)"


checked, rejected, shown = 0, 0, 0
seen_banner = False
for n, l in enumerate(lines, 1):
    if BANNER.match(l):
        seen_banner = True
        continue
    if not seen_banner:
        continue
    m = STATUS.match(l)
    if not m:
        continue
    t = int(m.group(1))
    if not (WARM <= t <= stop):
        continue
    checked += 1
    if not full.fullmatch(l):
        rejected += 1
        if shown < 10:
            print("  [FAIL] line %d (t=%ds): the %s grammar rejects it at the field '%s': %s" % (n, t, arm, first_bad(l), l[:140]))
            shown += 1
if checked and not rejected:
    print("  [PASS] grammar: %d status line(s) with %d <= t <= %d, all in the %s grammar" % (checked, WARM, stop, arm))
elif not checked:
    print("  [FAIL] grammar: no status line with %d <= t <= %d" % (WARM, stop))
print("checked=%d rejected=%d arm=%s stop=%d" % (checked, rejected, arm, stop))
sys.exit(0 if checked and not rejected else 1)
PYEOF
