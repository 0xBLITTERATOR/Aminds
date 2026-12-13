#!/usr/bin/env bash
#
# inject_sitting_r0586.sh - R0586 Gate 3, the owner's rule of 2026-11-25 (every foreseen sitting failure injected on the PC and shown DISTINGUISHABLE before an image is
# delivered; spec section 9 item 5). The F row cases G1-G6 are R0584's and R0585's, kept verbatim (the good log is a REAL committed capture of the shipped image,
# releases/R0583_NEON_Paths/tests/target/r0582_s1_f2.log, read in place; each case an edit of it in a scratch file, read by R0558's rule_l_reader.py). K1-K11 are
# R0586's own: the King's Quest I board-Oracle row (no input) read by read_h_kq1_r0586.py on edited copies of R0558's committed H capture and hand-made comparison
# outputs. X1-X4 run the machines: the rule-absent build (THIS release, the queue filled and never consumed: patch_count_r0586.py absent) against the corrected
# Reference and the corrected machine, on Kq.adf with no input, at EXACTLY the reader's minimum. N1-N5 list the failures the two rows CANNOT show (spec 9 item 5).
# Scratch only under /home/francesco/aminds-build/r0586-g3/; files removed by a path-confined unlink (no rm by variable). Two emulator processes at once at most.
# Usage: [R0586_ABSENT=<rule-absent build dir> R0586_HOST=<corrected build dir>] bash inject_sitting_r0586.sh <refexport_new> <oracle> [scratch-dir]
#        exit 0 iff every case reads as declared
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
RX="${1:?refexport_new}"; OR="${2:?oracle}"; S="${3:-/home/francesco/aminds-build/r0586-g3/inject}"; mkdir -p "$S"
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
# ---- B1-B4: row 1 read WITH --expect-boost (R0586's merge of main, 2026-12-13: R0587, ADR-0049 A1, FROZEN 2026-12-13, puts arm_boost=1 in the shipped config.txt and gives
# rule_l_reader.py the flag; R0586 sits at 1.8 GHz). The good captures are R0587's COMMITTED fixtures (the "[R0449 KS] t=" status lines of two real R0585 F Spooky captures,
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


# ---- R0586's own cases: the King's Quest I H row (no input) and the machine WITHOUT the rule ----
KR="$HERE/read_h_kq1_r0586.py"
MIN="$(sed -n 's/^MIN_FIELDS = \([0-9]*\).*/\1/p' "$KR")"; FD="$(sed -n 's/^FIRST_DIFF_FIELD = \([0-9]*\).*/\1/p' "$KR")"
[ -n "$MIN" ] && [ -n "$FD" ] && ok "read_h_kq1_r0586.py: FIRST_DIFF_FIELD $FD, MIN_FIELDS $MIN (= ceil($FD x 1.5))" || bad "read_h_kq1_r0586.py: the constants are not set"
python3 -I -B "$KR" --selftest "$HCAP" | tail -1 | grep -q PASS && ok "read_h_kq1_r0586.py --selftest: PASS" || bad "read_h_kq1_r0586.py --selftest"
python3 -I - "$HCAP" "$S" "${MIN:-0}" "${FD:-0}" <<'PYK'
import sys
cap, S, MIN, FD = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
L = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
open(S + "/k_noinput.log", "w").write("\n".join(L))
M = list(L); j = next(i for i, l in enumerate(M) if l.startswith("[BH] 300 ")); M.insert(j, "[BI] 299:1 key make 40")
open(S + "/k_key.log", "w").write("\n".join(M))
M = list(L); j = next(i for i, l in enumerate(M) if l.startswith("[BH] 300 ")); M.insert(j, "[BI] 299:1 mouse btn 1")
open(S + "/k_click.log", "w").write("\n".join(M))
# [R0586 Gate 3's return, 2026-12-13: K10/K11 added. The sat H capture carried "[BI] 0:14 key status 1", the keyboard's attach status posted at boot (field 0, line 14),
#  which the reader refused at Gate 4 (record section 31). K10: that record, placed before the first [BH] line as on the board, is NOT input (PASS); K11: a key
#  break is still input (K3 is the make).]
M = list(L); j = next(i for i, l in enumerate(M) if l.startswith("[BH] ")); M.insert(j, "[BI] 0:14 key status 1")
open(S + "/k_keystatus.log", "w").write("\n".join(M))
M = list(L); j = next(i for i, l in enumerate(M) if l.startswith("[BH] 300 ")); M.insert(j, "[BI] 299:1 key break 40")
open(S + "/k_keybreak.log", "w").write("\n".join(M))
for name, body in (("pass_min", "PASS over %d fields\nEXIT 0\n" % MIN), ("pass_short", "PASS over %d fields\nEXIT 0\n" % (MIN - 1)),
                   ("fail_fd", "FAIL at field %d: board (frame 1, serial 2, 313 barriers, fold aa) host (frame 1, serial 2, 313 barriers, fold bb)\nEXIT 1\n" % FD),
                   ("refused", "REFUSED: the capture's build id is not this refexport_new's\nEXIT 2\n"), ("damaged", "DAMAGED at field 77: a hash line is cut\nEXIT 3\n"),
                   ("noexit", "PASS over %d fields\n" % MIN), ("dirty", "PASS over %d fields NOT ADMISSIBLE (dirty build)\nEXIT 0\n" % MIN)):
    open(S + "/kcmp_" + name + ".out", "w").write(body)
PYK
kr() { python3 -I -B "$KR" "$S/$1" "$S/$2" 2>&1; echo "rc=$?"; }
o="$(kr k_noinput.log kcmp_pass_min.out)"; echo "$o" | grep -q "^PASS: " && echo "$o" | grep -q "rc=0" && ok "K1 no input, PASS over exactly MIN ($MIN) fields: PASS (rc 0)" || bad "K1: $o"
o="$(kr k_noinput.log kcmp_pass_short.out)"; echo "$o" | grep -q "INVALID SHORT" && echo "$o" | grep -q "rc=3" && ok "K2 PASS over MIN - 1 fields: INVALID SHORT (rc 3)" || bad "K2: $o"
o="$(kr k_key.log kcmp_pass_min.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "K3 a key pressed (a [BI] key record): INVALID INPUT (rc 3)" || bad "K3: $o"
o="$(kr k_click.log kcmp_pass_min.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "K4 a mouse click: INVALID INPUT (rc 3)" || bad "K4: $o"
o="$(kr k_keystatus.log kcmp_pass_min.out)"; echo "$o" | grep -q "^PASS: " && echo "$o" | grep -q "rc=0" && ok "K10 the keyboard attach status at boot ([BI] 0:14 key status 1, as on the sat capture): not input, PASS (rc 0)" || bad "K10: $o"
o="$(kr k_keybreak.log kcmp_pass_min.out)"; echo "$o" | grep -q "INVALID INPUT" && ok "K11 a key released (a [BI] key break record): INVALID INPUT (rc 3)" || bad "K11: $o"
o="$(kr k_noinput.log kcmp_fail_fd.out)"; echo "$o" | grep -q "FAIL ORACLE-FAIL" && echo "$o" | grep -q "rc=1" && echo "$o" | grep -q "field $FD " && ok "K5 the comparison says FAIL at field $FD (the rule-absent machine's first difference): FAIL ORACLE-FAIL (rc 1), the field named" || bad "K5: $o"
o="$(kr k_noinput.log kcmp_refused.out)"; echo "$o" | grep -q "INVALID REFUSED" && ok "K6 REFUSED (wrong image or diskette): INVALID REFUSED (rc 3)" || bad "K6: $o"
o="$(kr k_noinput.log kcmp_damaged.out)"; echo "$o" | grep -q "INVALID DAMAGED" && ok "K7 DAMAGED: INVALID DAMAGED (rc 3), the row is repeated once" || bad "K7: $o"
o="$(kr k_noinput.log kcmp_noexit.out)"; echo "$o" | grep -q "INVALID NO-EXIT" && ok "K8 a comparison output without its EXIT line: INVALID NO-EXIT (rc 3)" || bad "K8: $o"
o="$(kr k_noinput.log kcmp_dirty.out)"; echo "$o" | grep -q "INVALID NOT-ADMISSIBLE" && ok "K9 a dirty build: INVALID NOT-ADMISSIBLE (rc 3)" || bad "K9: $o"
# X: King's Quest I, NO input, the rule-absent build and the corrected build (R0586_ABSENT, R0586_HOST) at EXACTLY the reader's minimum: board_compare.sh runs the
# replay to n + 2 fields and compares the first n per field (frame, serial, barriers count, fold); n = MIN here.
unl() { python3 -I -B -c 'import os, sys
for p in sys.argv[1:]:
    p = os.path.realpath(p)
    if not p.startswith("/home/francesco/aminds-build/r0586-g3/"): sys.stderr.write("[WARN] refused " + p + "\n"); continue
    if os.path.isfile(p): os.unlink(p)' "$@"; }
if [ -n "${R0586_ABSENT:-}" ] && [ -n "${R0586_HOST:-}" ] && [ -n "$MIN" ]; then
  KQ=/home/francesco/Amiga_Floppy/Kq.adf; NM=$((MIN + 2)); P="nice -n 19"; mkdir -p "$S/x"
  $P "$R0586_ABSENT/refexport_new" --rom "$ROM" --adf "$KQ" --fields "$NM" --barriers "$S/x/abs.ambar" --out "$S/x/abs.m" > /dev/null 2>&1 & p1=$!
  $P "$R0586_HOST/refexport_new"   --rom "$ROM" --adf "$KQ" --fields "$NM" --barriers "$S/x/new.ambar" --out "$S/x/new.m" > /dev/null 2>&1 & p2=$!
  wait $p1 $p2
  "$OR" barriers --fold-fields "$S/x/abs.ambar" > "$S/x/abs.folds"; "$OR" barriers --fold-fields "$S/x/new.ambar" > "$S/x/new.folds"
  d="$(paste -d ' ' <(head -n "$MIN" "$S/x/abs.folds") <(head -n "$MIN" "$S/x/new.folds") | awk '{ if ($1 != $6 || $2 != $7 || $3 != $8 || $4 != $9 || $5 != $10) { print $1; exit } }')"
  [ "$d" = "$FD" ] && ok "X1 at EXACTLY the reader's minimum (n = $MIN, replay $NM fields): the rule-absent machine differs from the corrected one in the board's compared quantities first at field $d = FIRST_DIFF_FIELD: its board comparison reads FAIL at field $d (K5's reading)" || bad "X1: first differing field '$d', FIRST_DIFF_FIELD $FD"
  [ "$(wc -l < "$S/x/new.folds")" -ge $((MIN + 1)) ] && ok "X2 the corrected machine's replay holds $(wc -l < "$S/x/new.folds") fold partitions (>= n + 1 complete, as board_compare.sh requires)" || bad "X2: the replay is short"
  unl "$S/x/abs.ambar" "$S/x/new.ambar"
  $P "$R0586_HOST/refexport"     --rom "$ROM" --adf "$KQ" --fields "$NM" --title x --commit scratch --out "$S/x/rr.m" --rows "$S/x/rr.rows" > /dev/null 2>&1 & p1=$!
  $P "$R0586_HOST/refexport_new" --rom "$ROM" --adf "$KQ" --fields "$NM" --title x --commit scratch --out "$S/x/rn.m" --rows "$S/x/rn.rows" > /dev/null 2>&1 & p2=$!
  wait $p1 $p2
  $P "$R0586_ABSENT/refexport_new" --rom "$ROM" --adf "$KQ" --fields "$NM" --title x --commit scratch --out "$S/x/ra.m" --rows "$S/x/ra.rows" > /dev/null 2>&1
  nd="$(diff <(grep '^F ' "$S/x/rr.m") <(grep '^F ' "$S/x/rn.m") | grep -c '^<')"; v="$("$OR" frames --ref "$S/x/rr.rows" --new "$S/x/rn.rows" 2>&1 | grep -o 'VERDICT.*' | tail -1)"
  [ "$nd" = 0 ] && [ "$v" = "VERDICT PASS" ] && ok "X3 the corrected machine against the corrected Reference over the same $NM fields: F lines equal (0 differ), oracle frames $v: the PASS case at the minimum" || bad "X3: F differ $nd, $v"
  na="$(diff <(grep '^F ' "$S/x/rr.m") <(grep '^F ' "$S/x/ra.m") | grep -c '^<')"; fa="$(diff <(grep '^F ' "$S/x/rr.m") <(grep '^F ' "$S/x/ra.m") | grep -m1 '^<' | awk '{print $3}')"
  va="$("$OR" frames --ref "$S/x/rr.rows" --new "$S/x/ra.rows" 2>&1 | grep -o 'VERDICT.*' | tail -1)"
  [ "$na" -gt 0 ] && ok "X4 the rule-absent machine against the corrected Reference over the same $NM fields: $na F line(s) differ (first F field $fa), oracle frames $va" || bad "X4: the rule-absent machine's F lines equal the corrected Reference's ($va)"
  unl "$S/x/rr.rows" "$S/x/rn.rows" "$S/x/ra.rows"
else echo "  [SKIP] X1-X4 need R0586_ABSENT (the rule-absent build dir) and R0586_HOST (the corrected build dir)"; fi
# N: the foreseen failures the two rows CANNOT show (spec section 9 item 5), listed so that nobody reads the sitting as covering them:
echo "  [NOTE] N1 a wrong row order in a form King's Quest I does not execute: NOT sitting-detectable (host T-P3 and the mutants only)"
echo "  [NOTE] N2 the overlay alternative (M5): host-only, NOT sitting-detectable (Kickstart's OVL clear executes at \$FC0100, outside the overlay window, spec section 7)"
echo "  [NOTE] N3 a wrong queue state at reset (T-P7, T-P8): host-only, NOT sitting-detectable"
echo "  [NOTE] N4 the hashed members' cost: sitting-detectable only as a rule-L failure on row 1 (timing), never as a picture"
echo "  [NOTE] N5 JSR's row (WinUAE's order, T-P5j, M18): host-only (the two rows do not isolate it)"
echo "inject_sitting_r0586: $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
