#!/usr/bin/env bash
#
# inject_sitting_r0591.sh - R0591 Gate 3, the owner's rule of 2026-11-25 (every foreseen sitting failure injected on the PC and shown DISTINGUISHABLE before an image is delivered;
# spec section 7, docs/gate2/review.txt C7). The F row cases G1-G6 and B0-B4 are R0586's, kept verbatim (the good log is a REAL committed capture of the shipped image,
# releases/R0583_NEON_Paths/tests/target/r0582_s1_f2.log; the boosted and 1.5 GHz fixtures are R0587's, read in place at their pins; each case an edit in a scratch file, read by R0558's
# rule_l_reader.py [--expect-boost]). L1-L22 are R0591's own: the Blade Warrior board-Oracle row read by read_h_blade_r0591.py on edited copies of R0558's committed H capture
# (7,349 fields) with hand-made comparison and felt outputs: a good row, no press, a press before 110 s, two presses, a mouse click, another key, fire, a diagonal, player 2, a key
# after the press, a short tail, the three NOT-FELT readings, a missing felt output, and the comparison outputs of a FAIL, a REFUSED, a DAMAGED, no EXIT, a dirty build.
# X1-X7 RUN the machines: felt_blade_r0591.sh on synthetic captures whose [BH]/[BI] lines carry the script of each foreseen sitting (the base exporter against the candidate's, Blade
# Warrior): the good sitting (SPACE, F1, one direction at 5500 -> felt 3 fields later), no press, no keys, F1 too early, the press before 110 s, and the reader's reading of each.
# N1-N4 list the failures the two rows CANNOT show. Scratch only under /home/francesco/aminds-build/r0591-g3/; files removed by a path-confined unlink (no rm by variable).
# Two emulator processes at once at most.
# Usage: [R0591_BASE_RX=<base refexport_new>] bash inject_sitting_r0591.sh <refexport_new (candidate, at the images' identity)> <oracle> [scratch-dir]
#        exit 0 iff every case reads as declared
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
RX="${1:?refexport_new}"; OR="${2:?oracle}"; S="${3:-/home/francesco/aminds-build/r0591-g3/inject}"; mkdir -p "$S"
READER="$ROOT/releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py"
GOOD="$ROOT/releases/R0583_NEON_Paths/tests/target/r0582_s1_f2.log"
HCAP="$ROOT/releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/r0558_h_wb13.log"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; WB=/home/francesco/Amiga_Floppy/Wb13_1.adf
rc=0
ok() { echo "  [PASS] $*"; }; bad() { echo "  [FAIL] $*"; rc=1; }
rd() { python3 -I "$READER" "$1" 2>&1; }
python3 -I "$READER" --selftest | tail -1 | grep -q PASS && ok "rule_l_reader.py --selftest: PASS (-5000 passes, -5001 fails, ratio 99, throttled, 'none')" || bad "rule_l_reader.py --selftest"
out="$(rd "$GOOD")"; echo "$out" | grep -q "RULE L (restated) HOLDS" && ok "G1 the good capture: $(echo "$out" | sed -n 1p | cut -c1-90) -> HOLDS" || bad "G1 the good capture does not hold"
python3 -I - "$GOOD" "$S" <<'PY'
import re, sys
good, S = sys.argv[1], sys.argv[2]
L = open(good, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
idx = [i for i, l in enumerate(L) if l.startswith("[R0449 KS] t=") and " aw: " in l]
def edit(n, f):
    M = list(L); M[idx[n]] = f(M[idx[n]]); return "\n".join(M)
w = len(idx) // 2
open(S + "/g2_5001.log", "w").write(edit(w, lambda l: re.sub(r"lead_min_us=\S+", "lead_min_us=-5001", l)))
open(S + "/g2_5000.log", "w").write(edit(w, lambda l: re.sub(r"lead_min_us=\S+", "lead_min_us=-5000", l)))
open(S + "/g3_ratio.log", "w").write(edit(w, lambda l: re.sub(r" ratio=\d+ ", " ratio=99 ", l)))
open(S + "/g3_throttled.log", "w").write(edit(w, lambda l: re.sub(r"throttled=0x[0-9A-Fa-f]+", "throttled=0x00000008", l)))
open(S + "/g4_trunc.log", "w").write("\n".join(L[:idx[w]]) + "\n")
print(len(idx), "windows; edited window #%d" % w)
PY
out="$(rd "$S/g2_5001.log")"; echo "$out" | grep -q "DOES NOT HOLD" && echo "$out" | grep -q "FAIL: lead_min_us -5001 < -5000" && ok "G2 lead -5001 in one window: DOES NOT HOLD, 'FAIL: lead_min_us -5001 < -5000'" || bad "G2 -5001"
out="$(rd "$S/g2_5000.log")"; echo "$out" | grep -q "RULE L (restated) HOLDS" && ok "G2 lead exactly -5000: HOLDS (the boundary)" || bad "G2 -5000"
out="$(rd "$S/g3_ratio.log")"; echo "$out" | grep -q "DOES NOT HOLD" && echo "$out" | grep -q "FAIL: ratio 99" && ok "G3 ratio 99: DOES NOT HOLD, 'FAIL: ratio 99'" || bad "G3 ratio"
out="$(rd "$S/g3_throttled.log")"; echo "$out" | grep -q "DOES NOT HOLD" && echo "$out" | grep -q "FAIL: throttled 0x00000008" && ok "G3 throttled 0x00000008: DOES NOT HOLD, named" || bad "G3 throttled"
out="$(rd "$S/g4_trunc.log")"; n="$(echo "$out" | sed -n 1p | sed 's/.*: \([0-9]*\) windows (t = \([0-9]*\)\.\.\([0-9]*\)).*/\1 \2 \3/')"
echo "$out" | grep -q "RULE L (restated) HOLDS" && [ "$n" != "$(rd "$GOOD" | sed -n 1p | sed 's/.*: \([0-9]*\) windows (t = \([0-9]*\)\.\.\([0-9]*\)).*/\1 \2 \3/')" ] \
    && ok "G4 truncated capture: the reader HOLDS on what it read but prints windows/t range '$n' (the good capture: '$(rd "$GOOD" | sed -n 1p | sed 's/.*: \([0-9]*\) windows (t = \([0-9]*\)\.\.\([0-9]*\)).*/\1 \2 \3/')'): distinguishable by the count and the last t, which the Gate 4 threshold (the demo's length) refuses" || bad "G4 truncated"
out="$(REFEXPORT_NEW="$RX" ORACLE="$OR" bash "$ROOT/tools/board_compare.sh" "$HCAP" "$ROM" "$WB" 2>&1 | tail -3)"; echo "$out" | grep -q "^REFUSED" && ok "G5 another image's H capture: board_compare.sh $(echo "$out" | grep -m1 '^REFUSED' | cut -c1-170)" || bad "G5 board_compare did not refuse: $out"
out="$(REFEXPORT_NEW="$RX" ORACLE="$OR" bash "$ROOT/tools/board_compare.sh" "$HCAP" "$ROM" "/home/francesco/Amiga_Floppy/State of the Art (Spaceballs).adf" 2>&1 | tail -3)"; echo "$out" | grep -q "^REFUSED" && ok "G6 the wrong diskette (shadowed by G5, see the header): board_compare.sh $(echo "$out" | grep -m1 '^REFUSED' | cut -c1-170)" || bad "G6 board_compare did not refuse the wrong diskette: $out"
# ---- B1-B4: row 1 read WITH --expect-boost (R0591's merge of main, 2026-12-13: R0587, ADR-0049 A1, FROZEN 2026-12-13, puts arm_boost=1 in the shipped config.txt and gives
# rule_l_reader.py the flag; R0591 sits at 1.8 GHz). The good captures are R0587's COMMITTED fixtures (the "[R0449 KS] t=" status lines of two real R0585 F Spooky captures,
# the project's own text, no ADF or ROM bytes; releases/R0587_ARM_Boost/tests/target/fixtures/README.txt), read in place, their sha256 checked against R0587's pins. The three
# outcomes the run sheet names must read apart: (a) HOLDS on a boosted capture, (b) BOOST REFUSED on a 1.5 GHz capture whose rule L holds, (c) a rule-L failure on a boosted
# capture; B4 a capture cut mid-line. Edited copies in the scratch directory only. ----
FX="$ROOT/releases/R0587_ARM_Boost/tests/target/fixtures"; FB="$FX/r0585_f_spooky_boost_status.txt"; FU="$FX/r0585_f_spooky_status.txt"
rdb() { python3 -I "$READER" --expect-boost "$1" 2>&1; echo "rc=$?"; }
[ "$(sha256sum "$FB" 2>/dev/null | cut -d' ' -f1)" = a433c45abf6a0fc648e6a64238470c7ddeb0a9d62006f9b0aa22bb572890b5ff ] \
  && [ "$(sha256sum "$FU" 2>/dev/null | cut -d' ' -f1)" = 8ffe38466588d0e204c6d50da2b9e2f861af73f14c48ed8aeb35752c756c3021 ] \
  && ok "B0 R0587's two fixtures present at their pinned sha256 (boosted a433c45a..., 1.5 GHz 8ffe3846...)" || bad "B0 R0587's fixtures missing or not at their pins"
out="$(rdb "$FB")"; echo "$out" | grep -q "RULE L (restated) HOLDS" && echo "$out" | grep -q "^boost active: " && echo "$out" | grep -q "^EXPECT-BOOST HOLDS" && echo "$out" | grep -q "^rc=0" \
  && ! echo "$out" | grep -q "BOOST REFUSED\|BOOST THROTTLED\|BOOST TRUNCATED" \
  && ok "B1 (a) a boosted capture, --expect-boost: RULE L HOLDS, $(echo "$out" | grep -m1 '^boost active' | cut -c1-60)..., EXPECT-BOOST HOLDS (rc 0)" || bad "B1: $out"
out="$(rdb "$FU")"; echo "$out" | grep -q "RULE L (restated) HOLDS" && echo "$out" | grep -q "^BOOST REFUSED: " && echo "$out" | grep -q "^EXPECT-BOOST DOES NOT HOLD" && echo "$out" | grep -q "^rc=1" \
  && ! echo "$out" | grep -q "BOOST THROTTLED\|BOOST TRUNCATED" \
  && ok "B2 (b) a 1.5 GHz capture, --expect-boost: RULE L HOLDS but $(echo "$out" | grep -m1 '^BOOST REFUSED' | cut -c1-58)...; EXPECT-BOOST DOES NOT HOLD (rc 1): the boost, not rule L" || bad "B2: $out"
python3 -I - "$FB" "$S" <<'PYB'
import re, sys
fb, S = sys.argv[1], sys.argv[2]
raw = open(fb, "rb").read(); L = raw.decode("latin-1").split("\n")
idx = [i for i, l in enumerate(L) if l.startswith("[R0449 KS] t=") and " aw: " in l]
M = list(L); w = len(idx) // 2; M[idx[w]] = re.sub(r"lead_min_us=\S+", "lead_min_us=-5001", M[idx[w]])
open(S + "/b3_boost_lead5001.log", "w", encoding="latin-1").write("\n".join(M))
open(S + "/b4_boost_cut.log", "wb").write(raw[: len(raw) // 2])
print("B: %d windows in the boosted fixture; edited window #%d" % (len(idx), w))
PYB
out="$(rdb "$S/b3_boost_lead5001.log")"; echo "$out" | grep -q "RULE L (restated) DOES NOT HOLD" && echo "$out" | grep -q "FAIL: lead_min_us -5001 < -5000" && echo "$out" | grep -q "^EXPECT-BOOST HOLDS" && echo "$out" | grep -q "^rc=1" \
  && ok "B3 (c) a boosted capture with one window at lead -5001, --expect-boost: RULE L DOES NOT HOLD ('FAIL: lead_min_us -5001 < -5000'), EXPECT-BOOST HOLDS (rc 1): rule L, not the boost" || bad "B3: $out"
out="$(rdb "$S/b4_boost_cut.log")"; echo "$out" | grep -q "^BOOST TRUNCATED: " && echo "$out" | grep -q "^EXPECT-BOOST DOES NOT HOLD" && echo "$out" | grep -q "^rc=1" \
  && ok "B4 the boosted capture cut mid-line, --expect-boost: $(echo "$out" | grep -m1 '^BOOST TRUNCATED' | cut -c1-70)... (rc 1), and its window count is short (G4)" || bad "B4: $out"


# ---- R0591's own cases: the Blade Warrior H row (SPACE, F1, ONE direction) ----
BR="$HERE/read_h_blade_r0591.py"; FT="$HERE/felt_blade_r0591.sh"
python3 -I -B "$BR" --selftest "$HCAP" | tail -1 | grep -q PASS && ok "read_h_blade_r0591.py --selftest: PASS" || bad "read_h_blade_r0591.py --selftest"
python3 -I - "$HCAP" "$S" <<'PYL'
import re, sys
cap, S = sys.argv[1], sys.argv[2]
L = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
def make(name, recs):
    """recs: (field, text) inserted just before the [BH] line of that index (so they stand in the compared span)."""
    M = []; j = 0
    byf = {}
    for f, t in recs: byf.setdefault(f, []).append(t)
    for ln in L:
        if ln.startswith("[BH] "):
            for t in byf.get(j, []): M.append(re.sub(r"^\[BI\] \d+:", "[BI] %d:" % j, t))   # the tag's field is the field the record is applied in = the insertion index
            j += 1
        M.append(ln)
    open(S + "/l_" + name + ".log", "w", encoding="latin-1").write("\n".join(M))
KEYS = [(2250, "[BI] 2249:3 key make 40"), (2260, "[BI] 2259:3 key break 40"), (4750, "[BI] 4749:3 key make 50"), (4760, "[BI] 4759:3 key break 50")]
PRESS = [(5600, "[BI] 5599:5 joy sw 0x08"), (5700, "[BI] 5699:5 joy sw 0")]
make("good", [(0, "[BI] 0:14 key status 1")] + KEYS + PRESS)
make("nopress", [(0, "[BI] 0:14 key status 1")] + KEYS)
make("early", KEYS + [(5400, "[BI] 5399:5 joy sw 0x08"), (5500, "[BI] 5499:5 joy sw 0")])
make("edge", KEYS + [(5500, "[BI] 5499:5 joy sw 0x08"), (5600, "[BI] 5599:5 joy sw 0")])
make("two", KEYS + PRESS + [(6000, "[BI] 5999:5 joy sw 0x08"), (6100, "[BI] 6099:5 joy sw 0")])
make("click", KEYS + PRESS + [(3000, "[BI] 2999:6 mouse btn 1"), (3010, "[BI] 3009:6 mouse btn 0")])
make("otherkey", KEYS + [(3000, "[BI] 2999:3 key make 20"), (3010, "[BI] 3009:3 key break 20")] + PRESS)
make("fire", KEYS + [(5600, "[BI] 5599:5 joy sw 0x10"), (5700, "[BI] 5699:5 joy sw 0")])
make("diag", KEYS + [(5600, "[BI] 5599:5 joy sw 0x09"), (5700, "[BI] 5699:5 joy sw 0")])
make("p2", KEYS + [(5600, "[BI] 5599:5 joy sw 0x48"), (5700, "[BI] 5699:5 joy sw 0")])
make("keyafter", KEYS + PRESS + [(6000, "[BI] 5999:3 key make 50"), (6010, "[BI] 6009:3 key break 50")])
make("bk", KEYS + PRESS + [(6000, "[BK] 6000 rewind")])
FELT = {"ok": "FELT first=5603 differing=690 n=6700\n", "none": "FELT first=- differing=0 n=6700\n", "before": "FELT first=5599 differing=690 n=6700\n",
        "far": "FELT first=5620 differing=690 n=6700\n", "few": "FELT first=5603 differing=40 n=6700\n", "edge": "FELT first=5503 differing=690 n=6200\n"}
for k, v in FELT.items(): open(S + "/lfelt_" + k + ".out", "w").write(v)
open(S + "/lfelt_garbage.out", "w").write("the felt tool was never run\n")
CMP = {"pass": "PASS over 6700 fields (script 21191 events, host 6702 fields)\nEXIT 0\n", "pass_edge_short": "PASS over 6199 fields\nEXIT 0\n", "pass_edge": "PASS over 6200 fields\nEXIT 0\n",
       "fail": "FAIL at field 6001: board (frame 1, serial 2, 313 barriers, fold aa) host (frame 1, serial 2, 313 barriers, fold bb)\nEXIT 1\n",
       "refused": "REFUSED: the capture's build id is not this refexport_new's\nEXIT 2\n", "damaged": "DAMAGED at field 77: a hash line is cut\nEXIT 3\n",
       "noexit": "PASS over 6700 fields\n", "dirty": "PASS over 6700 fields NOT ADMISSIBLE (dirty build)\nEXIT 0\n"}
for k, v in CMP.items(): open(S + "/lcmp_" + k + ".out", "w").write(v)
PYL
lr() { python3 -I -B "$BR" "$S/$1" "$S/$2" "$S/$3" 2>&1; echo "rc=$?"; }
o="$(lr l_good.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "^PASS: " && echo "$o" | grep -q "rc=0" && ok "L1 SPACE, F1, one direction at 5600, PASS over 6700, felt at +3: PASS (rc 0)" || bad "L1: $o"
o="$(lr l_edge.log lcmp_pass_edge.out lfelt_edge.out)"; echo "$o" | grep -q "^PASS: " && ok "L1b the press at exactly field 5500 (110 s), PASS over 6200, felt at +3: PASS (the boundary)" || bad "L1b: $o"
o="$(lr l_nopress.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID NO-PRESS" && ok "L2 no direction pressed: INVALID NO-PRESS (rc 3)" || bad "L2: $o"
o="$(lr l_early.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID PRESS-EARLY" && ok "L3 the press at field 5400 (108 s): INVALID PRESS-EARLY (rc 3)" || bad "L3: $o"
o="$(lr l_two.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L4 a second press: INVALID INPUT (rc 3)" || bad "L4: $o"
o="$(lr l_click.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L5 a mouse click: INVALID INPUT (rc 3)" || bad "L5: $o"
o="$(lr l_otherkey.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L6 another key (A): INVALID INPUT (rc 3)" || bad "L6: $o"
o="$(lr l_fire.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L7 the fire button alone: INVALID INPUT (rc 3)" || bad "L7: $o"
o="$(lr l_diag.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L8 a diagonal: INVALID INPUT (rc 3)" || bad "L8: $o"
o="$(lr l_p2.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L9 player 2's joystick: INVALID INPUT (rc 3)" || bad "L9: $o"
o="$(lr l_keyafter.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L10 a key after the press: INVALID INPUT (rc 3)" || bad "L10: $o"
o="$(lr l_bk.log lcmp_pass.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "L11 a [BK] line: INVALID INPUT (rc 3)" || bad "L11: $o"
o="$(lr l_good.log lcmp_pass_edge_short.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID SHORT" && ok "L12 PASS over 6199 fields, press at 5600 (599 after): INVALID SHORT (rc 3)" || bad "L12: $o"
o="$(lr l_good.log lcmp_pass_edge.out lfelt_ok.out)"; echo "$o" | grep -q "^PASS: " && ok "L12b PASS over 6200 fields (600 after the press): PASS (the boundary)" || bad "L12b: $o"
o="$(lr l_good.log lcmp_pass.out lfelt_none.out)"; echo "$o" | grep -q "INVALID NOT-FELT" && echo "$o" | grep -q "NOT felt" && ok "L13 the press NOT felt (no F line differs): INVALID NOT-FELT (rc 3), the row repeated" || bad "L13: $o"
o="$(lr l_good.log lcmp_pass.out lfelt_before.out)"; echo "$o" | grep -q "INVALID NOT-FELT" && echo "$o" | grep -q "BEFORE the press" && ok "L14 the first difference BEFORE the press: INVALID NOT-FELT (rc 3)" || bad "L14: $o"
o="$(lr l_good.log lcmp_pass.out lfelt_far.out)"; echo "$o" | grep -q "INVALID NOT-FELT" && ok "L15 the first difference 21 fields after the press: INVALID NOT-FELT (rc 3)" || bad "L15: $o"
o="$(lr l_good.log lcmp_pass.out lfelt_few.out)"; echo "$o" | grep -q "INVALID NOT-FELT" && echo "$o" | grep -q "only 40" && ok "L16 only 40 F lines differ: INVALID NOT-FELT (rc 3)" || bad "L16: $o"
o="$(lr l_good.log lcmp_pass.out lfelt_garbage.out)"; echo "$o" | grep -q "INVALID NO-FELT" && ok "L17 a felt file without its FELT line: INVALID NO-FELT (rc 3)" || bad "L17: $o"
o="$(lr l_good.log lcmp_pass.out lfelt_absent.out)"; echo "$o" | grep -q "INVALID NO-FELT" && ok "L18 no felt file at all: INVALID NO-FELT (rc 3)" || bad "L18: $o"
o="$(lr l_good.log lcmp_fail.out lfelt_ok.out)"; echo "$o" | grep -q "FAIL ORACLE-FAIL" && echo "$o" | grep -q "rc=1" && ok "L19 the comparison says FAIL at field 6001: FAIL ORACLE-FAIL (rc 1)" || bad "L19: $o"
o="$(lr l_good.log lcmp_refused.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID REFUSED" && ok "L20 REFUSED (wrong image or diskette): INVALID REFUSED (rc 3)" || bad "L20: $o"
o="$(lr l_good.log lcmp_damaged.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID DAMAGED" && ok "L21 DAMAGED: INVALID DAMAGED (rc 3), the row is repeated once" || bad "L21: $o"
o="$(lr l_good.log lcmp_noexit.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID NO-EXIT" && ok "L22 a comparison output without its EXIT line: INVALID NO-EXIT (rc 3)" || bad "L22: $o"
o="$(lr l_good.log lcmp_dirty.out lfelt_ok.out)"; echo "$o" | grep -q "INVALID NOT-ADMISSIBLE" && ok "L23 a dirty build: INVALID NOT-ADMISSIBLE (rc 3)" || bad "L23: $o"
# X: the machines. felt_blade_r0591.sh on synthetic captures: [BH] 0..N-1 with the [BI] lines of each foreseen sitting, replayed by the base exporter and the candidate's.
unl() { python3 -I -B -c 'import os, sys
for p in sys.argv[1:]:
    p = os.path.realpath(p)
    if not p.startswith("/home/francesco/aminds-build/r0591-g3/"): sys.stderr.write("[WARN] refused " + p + "\n"); continue
    if os.path.isfile(p): os.unlink(p)' "$@"; }
BLADE="/home/francesco/Amiga_Floppy/Blade Warrior (1989)(ImageWorks)[cr FLT][t Goonies].adf"
if [ -n "${R0591_BASE_RX:-}" ] && [ -x "$R0591_BASE_RX" ]; then
  mkdir -p "$S/x"; NN=6700
  mkx() { python3 -I - "$S/x/$1.log" "$NN" "${@:2}" <<'PYX'
import sys
out, n = sys.argv[1], int(sys.argv[2]); recs = {}
for a in sys.argv[3:]:
    f, t = a.split("=", 1); recs.setdefault(int(f), []).append("[BI] %d:5 %s" % (f if False else int(f), t))
L = []
for j in range(n):
    for t in recs.get(j, []): L.append(t)
    L.append("[BH] %d x" % j)
open(out, "w").write("\n".join(L) + "\n")
PYX
  }
  runx() {   # runx <case> : felt, then the reader with a hand cmp PASS over NN
    nice -n 19 bash "$FT" "$S/x/$1.log" "$NN" "$R0591_BASE_RX" "$RX" "$ROM" "$BLADE" "$S/x/$1.felt.out" "$S/x/$1.work" > /dev/null 2>&1
    printf 'PASS over %d fields\nEXIT 0\n' "$NN" > "$S/x/$1.cmp.out"
    python3 -I -B "$BR" "$S/x/$1.log" "$S/x/$1.cmp.out" "$S/x/$1.felt.out" 2>&1 | tail -1
  }
  SP="2250=key make 40 2260=key break 40"; F1="4750=key make 50 4760=key break 50"
  mkx x1 "2250=key make 40" "2260=key break 40" "4750=key make 50" "4760=key break 50" "5600=joy sw 0x08" "5700=joy sw 0"
  o="$(runx x1)"; echo "$o" | grep -q "^PASS: " && ok "X1 the good sitting run on the machines (SPACE@2250, F1@4750, right@5600, released@5700, $NN fields): reader $(echo "$o" | cut -c1-150)" || bad "X1: $o"
  mkx x2 "2250=key make 40" "2260=key break 40" "4750=key make 50" "4760=key break 50"
  o="$(runx x2)"; echo "$o" | grep -q "INVALID NO-PRESS" && ok "X2 SPACE and F1 but NO press: INVALID NO-PRESS" || bad "X2: $o"
  mkx x3 "5600=joy sw 0x08" "5700=joy sw 0"
  o="$(runx x3)"; echo "$o" | grep -q "INVALID NOT-FELT" && ok "X3 the press with NO keys (the game never leaves its menu; measured: base and corrected F lines identical): $(echo "$o" | cut -c1-120)" || bad "X3: $o"
  mkx x4 "2250=key make 40" "2260=key break 40" "3000=key make 50" "3010=key break 50" "5600=joy sw 0x08" "5700=joy sw 0"
  o="$(runx x4)"; echo "$o" | grep -q "INVALID NOT-FELT" && ok "X4 F1 pressed too early (3000, the menu ignores it): the press is not felt: $(echo "$o" | cut -c1-120)" || bad "X4: $o"
  mkx x5 "2250=key make 40" "2260=key break 40" "4750=key make 50" "4760=key break 50" "5400=joy sw 0x08" "5500=joy sw 0"
  o="$(runx x5)"; echo "$o" | grep -q "INVALID PRESS-EARLY" && ok "X5 the press at 5400 (before 110 s), felt on the machines: INVALID PRESS-EARLY" || bad "X5: $o"
  mkx x6 "2250=key make 40" "2260=key break 40" "4750=key make 50" "4760=key break 50" "5600=joy sw 0x10" "5700=joy sw 0"
  o="$(runx x6)"; echo "$o" | grep -q "INVALID INPUT" && ok "X6 fire instead of a direction: INVALID INPUT" || bad "X6: $o"
  mkx x7 "2250=key make 40" "2260=key break 40" "4400=key make 50" "4410=key break 50" "5600=joy sw 0x08" "5700=joy sw 0"
  o="$(runx x7)"; echo "$o" | grep -q "INVALID NOT-FELT" && ok "X7 F1 at 4400 (too early: measured on the PC, with the press at 5600, 6000, 6400, 6800 or 7000 the base and corrected F lines are identical) and the press at 5600: NOT felt: $(echo "$o" | cut -c1-110)" || bad "X7: $o"
  unl "$S"/x/*.log "$S"/x/*.out "$S"/x/*.work/* 2>/dev/null
else echo "  [SKIP] X1-X7 need R0591_BASE_RX (the base refexport_new, e884ae3e)"; fi
echo "  [NOTE] N1 the write half of the mirror (a store to \$DF.. reaching a register): host-only (T-M2, T-M7); Blade Warrior's sitting does not exercise it (his Q4)"
echo "  [NOTE] N2 a mirror in another part of the bank than the game reads (JOY1DAT through \$DF..): the board row proves the game's own reads only; the other offsets are host-tested (T-M1..T-M10)"
echo "  [NOTE] N3 the Spooky timing cost of the wider gate: sitting-detectable only as a rule-L failure on row 1, never as a picture"
echo "  [NOTE] N4 a joystick on port 2 (player 2) or a mouse in port 1: refused by the reader (L9, L5); the game reads player 1's port"
echo "inject_sitting_r0591: $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
