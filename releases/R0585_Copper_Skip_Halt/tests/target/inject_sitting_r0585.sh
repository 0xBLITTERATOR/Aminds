#!/usr/bin/env bash
#
# inject_sitting_r0585.sh - R0585 Gate 3, the owner's rule of 2026-11-25 (every foreseen sitting failure injected on the PC and shown DISTINGUISHABLE before an image is delivered;
# docs/gate0/sitting_plan.txt, "GUASTI PREVISTI IN SEDUTA"; the F row cases G1-G6 are R0584's, kept; H1-H8 and X1-X2 are R0585's own: the Rainbow Islands row with its one click, and the rule-absent machine). The good log is a REAL committed capture of the shipped F image on Spooky Town
# (releases/R0583_NEON_Paths/tests/target/r0582_s1_f2.log, read in place, never copied into the repository); each case is an edit of it in a scratch file, read by
# releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py (rule L). The H row's cases run tools/board_compare.sh on the committed H capture of R0558
# (sitting_2026-11-15/r0558_h_wb13.log, another image: its banner id is not this candidate's) against the candidate's refexport_new:
#   G1 good capture -> HOLDS;       G2 lead -5001 in one window -> DOES NOT HOLD, "lead_min_us -5001 < -5000" (-5000 holds: the boundary);
#   G3 ratio 99 and throttled 0x00000008 in one window each -> DOES NOT HOLD, named;
#   G4 truncated (half the windows): the reader prints the window count and the t range - 111 of 222, last t 555 of 1110 - a count a human or the Gate 4 threshold refuses;
#   G5 the wrong image's H capture (another build id) -> board_compare.sh REFUSED, with the reason (the identity of the banner against refexport_new --version);
#   G6 the wrong diskette with the same capture -> REFUSED; on the PC this is SHADOWED by G5 (the build id is checked first, so the capture of another image is refused before the
#      medium_id is read); the medium_id refusal itself is shown by R0558's committed sitting_2026-11-15/r0558_h_wb13.cmp.refused_original_adf.out, and at Gate 4 on the candidate's own H capture.
# Usage: bash inject_sitting_r0585.sh <refexport_new> <oracle> [scratch-dir]      exit 0 iff every case reads as declared
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
RX="${1:?refexport_new}"; OR="${2:?oracle}"; S="${3:-${TMPDIR:-/tmp}/r0585_inject}"; mkdir -p "$S"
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

# ---- R0585's own cases: the Rainbow Islands H row (one left click, 600 fields after it) and the machine WITHOUT the rule ----
HR="$HERE/read_h_rainbow_r0585.py"
python3 -I -B "$HR" --selftest "$HCAP" | tail -1 | grep -q PASS && ok "read_h_rainbow_r0585.py --selftest: PASS" || bad "read_h_rainbow_r0585.py --selftest"
python3 -I - "$HCAP" "$S" <<'PY'
import sys
cap, S = sys.argv[1], sys.argv[2]
L = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
def with_click(field):
    M = list(L)
    j = next(i for i, l in enumerate(M) if l.startswith("[BH] %d " % field))
    k = max(i for i in range(j) if M[i].startswith("[BI] "))
    M[k] = M[k].replace("mouse btn 0", "mouse btn 1")
    return "\n".join(M)
open(S + "/h_click1000.log", "w").write(with_click(1000))
open(S + "/h_click500.log", "w").write(with_click(500))
open(S + "/h_noclick.log", "w").write("\n".join(L))
for name, body in (("pass2000", "PASS over 2000 fields\nEXIT 0\n"), ("pass1500", "PASS over 1500 fields\nEXIT 0\n"), ("fail1851", "FAIL at field 1851: row 12 differs\nEXIT 1\n"),
                   ("refused", "REFUSED: the capture's build id is not this refexport_new's\nEXIT 2\n"), ("damaged", "DAMAGED at field 77: a hash line is cut\nEXIT 3\n"), ("noexit", "PASS over 2000 fields\n")):
    open(S + "/cmp_" + name + ".out", "w").write(body)
PY
hr() { python3 -I -B "$HR" "$S/$1" "$S/$2" 2>&1; echo "rc=$?"; }
o="$(hr h_click1000.log cmp_pass2000.out)"; echo "$o" | grep -q "^PASS: " && echo "$o" | grep -q "click at field 1000, 1000 fields after" && echo "$o" | grep -q "rc=0" && ok "H1 click at field 1000, PASS over 2000 fields: PASS (rc 0)" || bad "H1 the good edited case: $o"
o="$(hr h_noclick.log cmp_pass2000.out)"; echo "$o" | grep -q "INVALID NO-CLICK" && echo "$o" | grep -q "rc=3" && ok "H2 the committed capture without a click, comparison PASS: INVALID NO-CLICK (rc 3): a clickless PASS shows nothing" || bad "H2: $o"
o="$(hr h_click1000.log cmp_pass1500.out)"; echo "$o" | grep -q "INVALID SHORT" && echo "$o" | grep -q "rc=3" && ok "H3 click at 1000, PASS over 1500 (500 after it): INVALID SHORT (rc 3)" || bad "H3: $o"
o="$(hr h_click500.log cmp_pass2000.out)"; echo "$o" | grep -q "INVALID CLICK-EARLY" && ok "H4 click at field 500 (10 s): INVALID CLICK-EARLY (rc 3)" || bad "H4: $o"
o="$(hr h_click1000.log cmp_fail1851.out)"; echo "$o" | grep -q "FAIL ORACLE-FAIL" && echo "$o" | grep -q "rc=1" && ok "H5 the comparison says FAIL at field 1851: FAIL ORACLE-FAIL (rc 1), the field named" || bad "H5: $o"
o="$(hr h_click1000.log cmp_refused.out)"; echo "$o" | grep -q "INVALID REFUSED" && ok "H6 REFUSED (wrong image or diskette): INVALID REFUSED (rc 3)" || bad "H6: $o"
o="$(hr h_click1000.log cmp_damaged.out)"; echo "$o" | grep -q "INVALID DAMAGED" && ok "H7 DAMAGED: INVALID DAMAGED (rc 3), the row is repeated" || bad "H7: $o"
o="$(hr h_click1000.log cmp_noexit.out)"; echo "$o" | grep -q "INVALID NO-EXIT" && ok "H8 a comparison output without its EXIT line: INVALID NO-EXIT (rc 3)" || bad "H8: $o"
# X: the machine WITHOUT the rule (the base's refexport_new) against the corrected Reference on Rainbow Islands: the Oracle FAILS, the corrected machine PASSES ($XF fields, default the whole campaign run of 13500; the rule's first change of the machine's state is field 1851, where the F lines first differ)
XF="${R0585_XFIELDS:-13500}"
if [ -n "${R0585_BASE:-}" ] && [ -n "${R0585_HOST:-}" ]; then
  RB="/home/francesco/Amiga_Floppy/Rainbow Islands.adf"; SPEC="$HERE/../host/inputs/mk.py.txt"; SRC="/home/francesco/aminds-build/research-games-campaign-wt/docs/research/games_campaign/scripts/C2/rainbow_islands.txt"
  mkdir -p "$S/x" && python3 -I -B "$SPEC" "$SRC" > "$S/x/script.txt" && P="taskset -c 0,1 nice -n 19"
  ( cd /home/francesco/aminds-build/games-survey && \
    $P "$R0585_HOST/refexport"     --rom "$ROM" --adf "$RB" --fields "$XF" --title x --commit scratch --script "$S/x/script.txt" --out "$S/x/ref.m" --rows "$S/x/ref.rows" > /dev/null 2>&1 & p1=$!
    $P "$R0585_BASE/refexport_new" --rom "$ROM" --adf "$RB" --fields "$XF" --title x --commit scratch --script "$S/x/script.txt" --out "$S/x/base.m" --rows "$S/x/base.rows" > /dev/null 2>&1 & p2=$!
    wait $p1 $p2 )
  ( cd /home/francesco/aminds-build/games-survey && $P "$R0585_HOST/refexport_new" --rom "$ROM" --adf "$RB" --fields "$XF" --title x --commit scratch --script "$S/x/script.txt" --out "$S/x/new.m" --rows "$S/x/new.rows" > /dev/null 2>&1 )
  o="$("$OR" frames --ref "$S/x/ref.rows" --new "$S/x/base.rows" 2>&1 | tail -2 | cut -c1-200)"; echo "$o" | grep -q "VERDICT FAIL" && ok "X1 the machine WITHOUT the rule vs the corrected Reference, Rainbow Islands $XF fields: $(echo "$o" | grep -o 'VERDICT.*' | tail -1) (first changed F field: $(diff <(grep '^F ' "$S/x/base.m") <(grep '^F ' "$S/x/ref.m") | grep -m1 '^<' | awk '{print $3}'))" || bad "X1: $o"
  o="$("$OR" frames --ref "$S/x/ref.rows" --new "$S/x/new.rows" 2>&1 | tail -2 | cut -c1-200)"; echo "$o" | grep -q "VERDICT PASS" && ok "X2 the corrected machine vs the corrected Reference, same $XF fields: VERDICT PASS" || bad "X2: $o"
  rm -f "$S/x/ref.rows" "$S/x/base.rows" "$S/x/new.rows"
  # X3/X4: the BOARD's own comparison quantities (tools/board_compare.sh step 5: per field frame, serial, barriers, fold, from `oracle barriers --fold-fields` of the replay), at EXACTLY the reader's minimum
  # (the click at 15 s = field 750, then 600 fields: N = 1350, the replay running two fields more as the board_compare does): the machine WITHOUT the rule differs, the corrected machine is equal to itself.
  echo "15.0 click" > "$S/x/click15.txt"; python3 -I -B "$SPEC" "$S/x/click15.txt" > "$S/x/click15.script"; NM=1352
  ( cd /home/francesco/aminds-build/games-survey && \
    $P "$R0585_BASE/refexport_new" --rom "$ROM" --adf "$RB" --fields "$NM" --script "$S/x/click15.script" --barriers "$S/x/base.ambar" --out "$S/x/bb.m" > /dev/null 2>&1 & p1=$!
    $P "$R0585_HOST/refexport_new" --rom "$ROM" --adf "$RB" --fields "$NM" --script "$S/x/click15.script" --barriers "$S/x/new.ambar" --out "$S/x/bn.m" > /dev/null 2>&1 & p2=$!
    wait $p1 $p2 )
  "$OR" barriers --fold-fields "$S/x/base.ambar" > "$S/x/base.folds"; "$OR" barriers --fold-fields "$S/x/new.ambar" > "$S/x/new.folds"
  d="$(paste -d ' ' <(head -n 1350 "$S/x/base.folds") <(head -n 1350 "$S/x/new.folds") | awk '{ if ($1 != $6 || $2 != $7 || $3 != $8 || $4 != $9 || $5 != $10) { print $1; exit } }')"
  [ -n "$d" ] && [ "$d" -ge 750 ] && [ "$d" -lt 1350 ] && ok "X3 at the reader's minimum (click at 15 s, 600 fields after it, N 1350): the machine WITHOUT the rule differs from the corrected one in the board's compared quantities at field $d = click + $((d-750)): the board's PASS would be refused (FAIL at field $d)" || bad "X3: first differing field '$d'"
  ( cd /home/francesco/aminds-build/games-survey && \
    $P "$R0585_HOST/refexport" --rom "$ROM" --adf "$RB" --fields "$NM" --script "$S/x/click15.script" --title x --commit scratch --out "$S/x/rr.m" --rows "$S/x/rr.rows" > /dev/null 2>&1 & p1=$!
    $P "$R0585_HOST/refexport_new" --rom "$ROM" --adf "$RB" --fields "$NM" --script "$S/x/click15.script" --title x --commit scratch --out "$S/x/rn.m" --rows "$S/x/rn.rows" > /dev/null 2>&1 & p2=$!
    wait $p1 $p2 )
  nd="$(diff <(grep '^F ' "$S/x/rr.m") <(grep '^F ' "$S/x/rn.m") | grep -c '^<')"; v="$("$OR" frames --ref "$S/x/rr.rows" --new "$S/x/rn.rows" 2>&1 | grep -o 'VERDICT.*' | tail -1)"
  [ "$nd" = 0 ] && [ "$v" = "VERDICT PASS" ] && ok "X4 the corrected machine against the corrected Reference over the same $NM fields (click at 15 s): F lines equal (0 differ), oracle frames $v: the PASS case at the reader's minimum length" || bad "X4: F differ $nd, $v"
  rm -f "$S/x/rr.rows" "$S/x/rn.rows"
  rm -f "$S/x/base.ambar" "$S/x/new.ambar"
else echo "  [SKIP] X1/X2 need R0585_BASE (the base's refexport_new dir) and R0585_HOST (the corrected build dir)"; fi
echo "inject_sitting_r0585: $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
