#!/usr/bin/env bash
#
# inject_sitting_r0584.sh - R0584 Gate 3, the owner's rule of 2026-11-25 (every foreseen sitting failure injected on the PC and shown DISTINGUISHABLE before an image is delivered;
# docs/gate0/sitting_plan.txt, "GUASTI PREVISTI IN SEDUTA", items 1, 3, 4, 5). The good log is a REAL committed capture of the shipped F image on Spooky Town
# (releases/R0583_NEON_Paths/tests/target/r0582_s1_f2.log, read in place, never copied into the repository); each case is an edit of it in a scratch file, read by
# releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py (rule L). The H row's cases run tools/board_compare.sh on the committed H capture of R0558
# (sitting_2026-11-15/r0558_h_wb13.log, another image: its banner id is not this candidate's) against the candidate's refexport_new:
#   G1 good capture -> HOLDS;       G2 lead -5001 in one window -> DOES NOT HOLD, "lead_min_us -5001 < -5000" (-5000 holds: the boundary);
#   G3 ratio 99 and throttled 0x00000008 in one window each -> DOES NOT HOLD, named;
#   G4 truncated (half the windows): the reader prints the window count and the t range - 111 of 222, last t 555 of 1110 - a count a human or the Gate 4 threshold refuses;
#   G5 the wrong image's H capture (another build id) -> board_compare.sh REFUSED, with the reason (the identity of the banner against refexport_new --version);
#   G6 the wrong diskette with the same capture -> REFUSED; on the PC this is SHADOWED by G5 (the build id is checked first, so the capture of another image is refused before the
#      medium_id is read); the medium_id refusal itself is shown by R0558's committed sitting_2026-11-15/r0558_h_wb13.cmp.refused_original_adf.out, and at Gate 4 on the candidate's own H capture.
# Usage: bash inject_sitting_r0584.sh <refexport_new> <oracle> [scratch-dir]      exit 0 iff every case reads as declared
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
RX="${1:?refexport_new}"; OR="${2:?oracle}"; S="${3:-${TMPDIR:-/tmp}/r0584_inject}"; mkdir -p "$S"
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
echo "inject_sitting_r0584: $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
