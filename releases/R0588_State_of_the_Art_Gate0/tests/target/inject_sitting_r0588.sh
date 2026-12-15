#!/usr/bin/env bash
#
# inject_sitting_r0588.sh - R0588 Gate 0, the owner's rule of 2026-11-25 (every foreseen sitting failure injected on the PC and shown DISTINGUISHABLE before an image is
# delivered). The two rows of the sitting: F (read_f_sota_r0588.py) and H (read_h_sota_r0588.py, board_compare_exit.sh). The good F capture is a REAL board capture of the
# shipped image at 1.8 GHz (R0587's fixture releases/R0587_ARM_Boost/tests/target/fixtures/r0585_f_spooky_boost_status.txt: Spooky Town, 77 windows, t = 5..385, read in
# place; it is Spooky Town and not State of the Art, which has no capture on this machine yet: the reader reads status lines, and the banner is the row's own, added by the
# case maker); the 1.5 GHz one is its sibling (181 windows). The good H capture is R0558's committed H capture (releases/R0558_Spooky_Core0/tests/target/
# sitting_2026-11-15/r0558_h_wb13.log, 7,349 [BH] lines), its banner replaced by the row's own in a scratch copy. Each case is an edit of one of them in a scratch file
# (mk_case_r0588.py), never in place. Comparison outputs for the H row are hand-made in board_compare_exit.sh's own words (R0586's K-cases did the same), except
# the two REFUSED cases, which are the REAL tools run on the scratch captures.
# Scratch only under /home/francesco/aminds-build/r0588-g0/; files removed by a path-confined unlink. No emulator is run here (the REFUSED cases stop before any replay).
# Usage: bash inject_sitting_r0588.sh <build-r0588-cmp dir> [scratch-dir]      exit 0 iff every case reads as declared
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
CMP="${1:?the build-r0588-cmp directory (refexport_new, refexport_xd, oracle)}"; S="${2:-/home/francesco/aminds-build/r0588-g0/inject}"; mkdir -p "$S"
FR="$HERE/read_f_sota_r0588.py"; HR="$HERE/read_h_sota_r0588.py"; MK="$HERE/mk_case_r0588.py"
FX="$ROOT/releases/R0587_ARM_Boost/tests/target/fixtures"; GOODS="$FX/r0585_f_spooky_boost_status.txt"; SLOWS="$FX/r0585_f_spooky_status.txt"
HCAP="$ROOT/releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/r0558_h_wb13.log"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; SOTA="/home/francesco/Amiga_Floppy/State of the Art (Spaceballs).adf"
rc=0
ok() { echo "  [PASS] $*"; }; bad() { echo "  [FAIL] $*"; rc=1; }
mk() { python3 -I -B "$MK" "$@"; }
fr() { local o r; o="$(python3 -I -B "$FR" "$@" 2>&1)"; r=$?; echo "$o"; echo "rc=$r"; }
has() { echo "$1" | grep -qF -- "$2"; }
# the pinned inputs
[ "$(sha256sum "$GOODS" | cut -d' ' -f1)" = a433c45abf6a0fc648e6a64238470c7ddeb0a9d62006f9b0aa22bb572890b5ff ] && [ "$(sha256sum "$SLOWS" | cut -d' ' -f1)" = 8ffe38466588d0e204c6d50da2b9e2f861af73f14c48ed8aeb35752c756c3021 ] \
    && ok "F0 R0587's two fixtures present at their pinned sha256 (boosted a433c45a..., 1.5 GHz 8ffe3846...)" || bad "F0 the fixtures are not the pinned ones"
python3 -I -B "$FR" --selftest > "$S/f_selftest.out" 2>&1 && ok "read_f_sota_r0588.py --selftest: $(tail -1 "$S/f_selftest.out")" || bad "read_f_sota_r0588.py --selftest"
python3 -I -B "$HR" --selftest "$HCAP" > "$S/h_selftest.out" 2>&1 && ok "read_h_sota_r0588.py --selftest: $(tail -1 "$S/h_selftest.out")" || bad "read_h_sota_r0588.py --selftest"

echo "--- ROW 1 (F): the good reading and what it prints"
mk keep "$GOODS" "$S/f_good.log"; o="$(fr "$S/f_good.log")"
{ has "$o" "F READING: VALID" && has "$o" "rc=0" && has "$o" "B1 (rule L as on Spooky Town: every window lead_min_us >= -5000, ratio 100, throttled 0): HOLDS" && has "$o" "B2 (strict from t=30: no late field, no cdrop/fdrop/frep): DOES NOT HOLD"; } \
    && ok "F1 the good capture (77 windows, t=5..385, 1.8 GHz): VALID rc 0; B1 HOLDS; B2 DOES NOT HOLD (the real cdrop/fdrop/frep of the run, printed); B3 not set" || bad "F1: $o"
echo "$o" | grep -E "^(summary|LATE|DROPPED|B[123]|ratio:|health)" | sed 's/^/        /'

echo "--- ROW 1 (F): validity failures, each its own name, rc 3 (the row is repeated, never read)"
chk3() { local id="$1" want="$2" desc="$3"; shift 3; local o; o="$(fr "$@")"; has "$o" "INVALID $want" && has "$o" "rc=3" && ok "$id $desc: INVALID $want (rc 3): $(echo "$o" | grep -m1 "^INVALID" | cut -c1-170)" || bad "$id $desc: $o"; }
mk cut-after "$GOODS" "$S/f_trunc200.log" 200; chk3 F2 SHORT "a capture cut at t=200 (before the demo's end page, field 12,770 = t 255)" "$S/f_trunc200.log"
mk cut-mid "$GOODS" "$S/f_truncmid.log" 300; chk3 F3 DAMAGED "a capture cut in the middle of the t=300 status line (the power-off or the receive path)" "$S/f_truncmid.log"
mk lose "$GOODS" "$S/f_lose.log" 150; chk3 F4 DAMAGED "the t=150 window lost (R-UART-RX-DAMAGE: a lost line)" "$S/f_lose.log"
mk corrupt "$GOODS" "$S/f_corrupt.log" 150; chk3 F5 DAMAGED "one damaged byte in the t=150 window" "$S/f_corrupt.log"
mk keep "$GOODS" "$S/f_wb13.log" --banner wb13; chk3 F6 WRONG-IMAGE "another diskette (Wb13_1.adf) in the banner" "$S/f_wb13.log"
mk keep "$GOODS" "$S/f_old.log" --banner old; chk3 F7 WRONG-IMAGE "another image (r0586-f) in the banner" "$S/f_old.log"
mk keep "$GOODS" "$S/f_hash.log" --banner hash; chk3 F8 WRONG-IMAGE "the hash image's banner (the H row's image booted on the F row's place)" "$S/f_hash.log"
mk keep "$GOODS" "$S/f_nobanner.log" --banner none; chk3 F9 NO-BANNER "no banner line (the boot lines lost)" "$S/f_nobanner.log"
mk keep "$SLOWS" "$S/f_slow.log"; chk3 F10 BOOST-REFUSED "the 1.5 GHz capture (the firmware refused arm_boost, or the config.txt was not the folder's)" "$S/f_slow.log"
mk fatal "$GOODS" "$S/f_fatal.log" 200; chk3 F11 FATAL "a FATAL line at t=200" "$S/f_fatal.log"
mk reset "$GOODS" "$S/f_reset.log" 200; chk3 F12 DAMAGED "a reset in the run (t falls from 200 to 5: /KBRST or a key)" "$S/f_reset.log"
mk flipref "$GOODS" "$S/f_flipref.log" 100; chk3 F13 NO-FLIP "a status line with flip: refused" "$S/f_flipref.log"
# the boundary of the coverage rule: the first window whose frame is >= 13,020 is the last that is needed
FIRST="$(python3 -I -B - "$GOODS" <<'PY'
import re, sys
for l in open(sys.argv[1], "rb").read().decode("latin-1").split("\n"):
    m = re.match(r"\[R0449 KS\] t=(\d+)s frame=(\d+) ", l)
    if m and int(m.group(2)) >= 13020: print(m.group(1)); break
PY
)"
mk cut-after "$GOODS" "$S/f_edge_ok.log" "$FIRST"; mk cut-after "$GOODS" "$S/f_edge_short.log" "$((FIRST - 5))"
o="$(fr "$S/f_edge_ok.log")"; has "$o" "rc=0" && ok "F14 the coverage boundary: cut after t=$FIRST (the first window with frame >= 13,020): VALID rc 0" || bad "F14 ok side: $o"
o="$(fr "$S/f_edge_short.log")"; has "$o" "INVALID SHORT" && has "$o" "rc=3" && ok "F14 the coverage boundary: cut after t=$((FIRST - 5)): INVALID SHORT (rc 3)" || bad "F14 short side: $o"
mk nul-boot "$GOODS" "$S/f_nulboot.log"; o="$(fr "$S/f_nulboot.log")"; { has "$o" "2 NUL byte(s) removed before reading" && has "$o" "rc=0"; } && ok "F15 NUL bytes in the boot lines only: counted (2), the reading VALID rc 0 (they touch no window)" || bad "F15: $o"
mk nul "$GOODS" "$S/f_nul.log" 150; o="$(fr "$S/f_nul.log")"; { has "$o" "3 NUL byte(s) removed before reading" && has "$o" "rc=0"; } && ok "F16 3 NUL bytes inside the t=150 line: removed and counted (3); the line reads whole, VALID rc 0 (the count is printed so that he can see them)" || bad "F16: $o"

echo "--- ROW 1 (F): read failures, rc 1, named"
chk1() { local id="$1" want="$2" desc="$3"; shift 3; local o; o="$(fr "$@")"; has "$o" "F READING: VALID, FAILS: $want" && has "$o" "rc=1" && ok "$id $desc: FAILS ($want), rc 1" || bad "$id $desc: $o"; }
mk ratio "$GOODS" "$S/f_ratio99.log" 100 99; chk1 F17 "ratio below 100 at t=100" "ratio 99 at t=100 (a slow window; the board was not paced there)" "$S/f_ratio99.log"
mk thr "$GOODS" "$S/f_thr.log" 150 00000008; chk1 F18 "throttled at t=150" "throttled 0x00000008 at t=150 (a throttled board)" "$S/f_thr.log"
mk ratio "$GOODS" "$S/f_ratio99_early.log" 20 99; o="$(fr "$S/f_ratio99_early.log")"; { has "$o" "rc=0" && has "$o" "in the first 30 s (t<30): 1 window(s) below 100 (t=20)"; } \
    && ok "F19 ratio 99 at t=20 (the loading): by default VALID rc 0, and COUNTED aloud ('in the first 30 s (t<30): 1 window(s) below 100 (t=20)'): his question how the first 30 s are read" || bad "F19: $o"
o="$(fr --ratio-from 0 "$S/f_ratio99_early.log")"; { has "$o" "FAILS: ratio below 100 at t=20" && has "$o" "rc=1"; } && ok "F19 the same with --ratio-from 0 (the Roadmap's 'never below 100' read from power-on): FAILS at t=20, rc 1" || bad "F19b: $o"

echo "--- ROW 1 (F): the bound options B1-B3 each fail on its own count (the reading is VALID rc 0: the bound is his, not judged)"
b() { local id="$1" desc="$2" f="$3" want="$4"; shift 4; local o; o="$(fr "$@" "$f")"; { has "$o" "rc=0" && has "$o" "$want"; } && ok "$id $desc: $want" || bad "$id $desc: $o"; }
mk lead "$GOODS" "$S/f_lead5001.log" 100 -5001; b B1a "lead_min_us -5001 at t=100" "$S/f_lead5001.log" "B1 (rule L as on Spooky Town: every window lead_min_us >= -5000, ratio 100, throttled 0): DOES NOT HOLD (1 window(s) under -5000"
mk lead "$GOODS" "$S/f_lead5000.log" 100 -5000; b B1b "lead_min_us exactly -5000 at t=100 (the boundary)" "$S/f_lead5000.log" "B1 (rule L as on Spooky Town: every window lead_min_us >= -5000, ratio 100, throttled 0): HOLDS"
mk awlate "$GOODS" "$S/f_late1.log" 100 1; b B2a "ONE late field in one window (lead stays > 0 in the edit)" "$S/f_late1.log" "B2 (strict from t=30: no late field, no cdrop/fdrop/frep): DOES NOT HOLD (late 1,"
mk freeze "$GOODS" "$S/f_clean.log" 30; o="$(fr "$S/f_clean.log")"; { has "$o" "rc=0" && has "$o" "B2 (strict from t=30: no late field, no cdrop/fdrop/frep): HOLDS" && has "$o" "B1 (rule L as on Spooky Town: every window lead_min_us >= -5000, ratio 100, throttled 0): HOLDS"; } \
    && ok "B2b a capture with no late field and no drop or repeat from t=30 (edited from the real one): B2 HOLDS, B1 HOLDS" || bad "B2b: $o"
python3 -I -B - "$S/f_clean.log" "$S/f_clean_cdrop1.log" <<'PY'
import re, sys
out = []
for l in open(sys.argv[1], "rb").read().decode("latin-1").split("\n"):
    m = re.match(r"\[R0449 KS\] t=(\d+)s", l)
    if m and int(m.group(1)) >= 150: l = re.sub(r" cdrop=(\d+)", lambda x: " cdrop=%d" % (int(x.group(1)) + 1), l, count=1)
    out.append(l)
open(sys.argv[2], "wb").write("\n".join(out).encode("latin-1"))
PY
b B2c "the clean capture plus ONE cdrop at t=150 (one field never shown)" "$S/f_clean_cdrop1.log" "B2 (strict from t=30: no late field, no cdrop/fdrop/frep): DOES NOT HOLD (late 0, cdrop 1,"
mk awlate "$GOODS" "$S/f_late40.log" 100 40; b B3a "40 late fields of 250 at t=100 (B3 N=2 per 1000, M=5 ms)" "$S/f_late40.log" "B3 (at most 2 late per 1000 and none late by more than 5 ms): DOES NOT HOLD" --b3 2,5
b B3b "the good capture under B3 N=2, M=5" "$S/f_good.log" "B3 (at most 2 late per 1000 and none late by more than 5 ms): HOLDS" --b3 2,5
mk lead "$GOODS" "$S/f_lead9000.log" 100 -9000; b B3c "one window at lead -9000 us (later than M=5 ms) with 0 late fields counted" "$S/f_lead9000.log" "B3 (at most 2 late per 1000 and none late by more than 5 ms): DOES NOT HOLD (0.00 per 1000; 1 window(s) later than 5 ms)" --b3 2,5
mk fdrop "$GOODS" "$S/f_fdrop.log" 100 50; o="$(fr "$S/f_fdrop.log")"; has "$o" "fdrop 94 (" && ok "B4 50 more fdrop at t=100: the DROPPED line names fdrop 94 (44 real + 50)" || bad "B4: $o"

echo "--- ROW 2 (H): the board Oracle on State of the Art, read_h_sota_r0588.py"
python3 -I -B - "$HCAP" "$S/h_good.log" "$MK" <<'PY'
import re, sys
src = open(sys.argv[1], "rb").read().decode("latin-1")
mk = open(sys.argv[3]).read()
ban = re.search(r'"hash": "([^"]*)"', mk).group(1)
src = re.sub(r"=== Aminds IMAGE: r0558-bench-h \[[^\n]*?\] ===", lambda m: ban, src, count=1)
open(sys.argv[2], "wb").write(src.encode("latin-1"))
PY
grep -a -c "=== Aminds IMAGE: r0588-h" "$S/h_good.log" | grep -qx 1 && ok "H0 the good H capture: R0558's committed capture, banner replaced by the row's own (r0588-h, State of the Art, board-hash=on id=e884ae3e)" || bad "H0 the banner was not replaced"
# the row's own capture banner variants
python3 -I -B - "$S/h_good.log" "$S" <<'PY'
import sys
t = open(sys.argv[1], "rb").read().decode("latin-1"); S = sys.argv[2]
b = [l for l in t.split("\n") if "=== Aminds IMAGE" in l][0]
open(S + "/h_fbanner.log", "wb").write(t.replace(b, b.replace("r0588-h", "r0588-f").replace("board-hash=on", "flip-core=on")).encode("latin-1"))
open(S + "/h_wb13.log", "wb").write(t.replace(b, b.replace("State of the Art (Spaceballs)", "Wb13_1")).encode("latin-1"))
open(S + "/h_nobanner.log", "wb").write(t.replace(b + "\n", "").encode("latin-1"))
bh = t.split("\n"); idx = [i for i, l in enumerate(bh) if l.startswith("[BH] ")]
i = idx[len(idx) // 2]
open(S + "/h_key.log", "wb").write("\n".join(bh[:i] + ["[BI] 3:1 key make 69"] + bh[i:]).encode("latin-1"))
open(S + "/h_click.log", "wb").write("\n".join(bh[:i] + ["[BI] 3:1 mouse btn 1"] + bh[i:]).encode("latin-1"))
open(S + "/h_keystatus.log", "wb").write("\n".join(bh[:idx[0]] + ["[BI] 0:14 key status 1"] + bh[idx[0]:]).encode("latin-1"))
open(S + "/h_bk.log", "wb").write("\n".join(bh[:i] + ["[BK] 0 x"] + bh[i:]).encode("latin-1"))
PY
cm() { # cm <name> <pass n | none> <exit> [extra lines...]  -> a comparison output in board_compare_exit.sh's own words
    local f="$S/$1.cmp"; local n="$2" e="$3"; shift 3
    { for l in "$@"; do echo "$l"; done; [ "$n" != none ] && echo "PASS over $n fields"; [ "$e" != none ] && echo "EXIT $e"; } > "$f"; }
hr() { local o r; o="$(python3 -I -B "$HR" "$@" 2>&1)"; r=$?; echo "$o"; echo "rc=$r"; }
cm c_full 13000 0 "BF: 13000 lines equal, 1 not compared"
cm c_part 6121 3 "DAMAGED at [BH] 6121: lost UART lines"
cm c_floor 3100 0; cm c_short 3099 0; cm c_12769 12769 0; cm c_12770 12770 0
cm c_fail none 1 "FAIL at field 4123: board and host differ in frame_hash"
cm c_failbf none 1 "FAIL at [BF] 9001: board 0123 12, host 4567 12"
cm c_damfirst none 3 "DAMAGED at field 0: no valid [BH] line"
cm c_refused none 2 "REFUSED: build id: the capture's 3ee7fce8, the exporter's e884ae3e"
cm c_noexit 13000 none; cm c_dirty none 0 "PASS over 13000 fields - NOT ADMISSIBLE (dirty build)"
hk() { local id="$1" want="$2" code="$3" desc="$4"; shift 4; local o; o="$(hr "$@")"; has "$o" "$want" && has "$o" "rc=$code" && ok "$id $desc: $want (rc $code)" || bad "$id $desc: $o"; }
hk H1 "COVERAGE FULL" 0 "PASS over 13,000 fields: the whole demo" "$S/h_good.log" "$S/c_full.cmp"
hk H2 "COVERAGE PARTIAL: 6121 of 12770" 0 "R0563's shape, PASS over 6,121 then DAMAGED (EXIT 3): the cut is SAID, the row stands (floor 3,100)" "$S/h_good.log" "$S/c_part.cmp"
hk H3 "the run was cut by DAMAGED at [BH] 6121" 0 "the same: the damage named in the verdict line" "$S/h_good.log" "$S/c_part.cmp"
hk H4 "PASS: PASS over 3100 fields" 0 "exactly the floor 3,100" "$S/h_good.log" "$S/c_floor.cmp"
hk H5 "INVALID SHORT" 3 "3,099 fields (one under the floor)" "$S/h_good.log" "$S/c_short.cmp"
hk H6 "INVALID SHORT: PASS over 12769 fields, 12770 required" 3 "--need 12770 (the whole-demo coverage, if he asks it): 12,769 is SHORT" --need 12770 "$S/h_good.log" "$S/c_12769.cmp"
hk H7 "PASS: PASS over 12770 fields" 0 "--need 12770: 12,770 passes" --need 12770 "$S/h_good.log" "$S/c_12770.cmp"
hk H8 "FAIL ORACLE-FAIL: the board and the host first differ at field 4123" 1 "the comparison says FAIL at field 4123" "$S/h_good.log" "$S/c_fail.cmp"
hk H9 "FAIL ORACLE-FAIL: the board and the host first differ at field 9001" 1 "the comparison says FAIL at [BF] 9001" "$S/h_good.log" "$S/c_failbf.cmp"
hk H10 "INVALID INPUT" 3 "a key pressed" "$S/h_key.log" "$S/c_full.cmp"
hk H11 "INVALID INPUT" 3 "a mouse click" "$S/h_click.log" "$S/c_full.cmp"
hk H12 "INVALID INPUT" 3 "a [BK] line" "$S/h_bk.log" "$S/c_full.cmp"
hk H13 "PASS: PASS over 13000" 0 "the keyboard attach status 'key status 1' at boot is not input" "$S/h_keystatus.log" "$S/c_full.cmp"
hk H14 "INVALID DAMAGED" 3 "damage before any verdict" "$S/h_good.log" "$S/c_damfirst.cmp"
hk H15 "INVALID REFUSED" 3 "the comparison REFUSED (build id, ROM or diskette)" "$S/h_good.log" "$S/c_refused.cmp"
hk H16 "INVALID NO-EXIT" 3 "a comparison output without its EXIT line" "$S/h_good.log" "$S/c_noexit.cmp"
hk H17 "INVALID NOT-ADMISSIBLE" 3 "a dirty build" "$S/h_good.log" "$S/c_dirty.cmp"
hk H18 "INVALID WRONG-IMAGE" 3 "the F image's banner on the H row's capture" "$S/h_fbanner.log" "$S/c_full.cmp"
hk H19 "INVALID WRONG-IMAGE" 3 "another diskette (Wb13_1.adf) in the banner" "$S/h_wb13.log" "$S/c_full.cmp"
hk H20 "INVALID NO-BANNER" 3 "no banner" "$S/h_nobanner.log" "$S/c_full.cmp"
echo "--- ROW 2 (H): a garbled [BI] line against the compared range (2026-12-14: the first capture's 'INVALID INPUT' on '[BI] 609136dcad' was the reader's defect)"
python3 -I -B - "$S/h_good.log" "$S" <<'PY'
import sys
t = open(sys.argv[1], "rb").read().decode("latin-1").split("\n"); S = sys.argv[2]
at = {int(l.split()[1]): i for i, l in enumerate(t) if l.startswith("[BH] ") and l.split()[1].isdigit()}
tail, inside = at[7000], at[3000]          # the compared range is [BH] 0..6999 (PASS over 7000 fields)
w = lambda n, ins, pos: open(S + "/" + n, "wb").write("\n".join(t[:pos + 1] + ins + t[pos + 1:]).encode("latin-1"))
w("h_garb_tail.log", ["[BI] 609136dcad"], tail)
w("h_garb_inside.log", ["[BI] 609136dcad"], inside)
w("h_input_tail.log", ["[BI] 7005:1 key make 69"], tail)
PY
cm c_dmg7000 7000 3 "DAMAGED at field 7000: index 7004 where 7000 was due - fields 0..6999 compared"
hk H23 "1 garbled [BI] line in the damaged tail, not counted as input" 0 "a garbled [BI] line after the last compared field (PASS over 7000 then DAMAGED): PASS, the note said" "$S/h_garb_tail.log" "$S/c_dmg7000.cmp"
hk H24 "INVALID DAMAGED: 1 garbled [BI] line(s) inside the compared range" 3 "the same garbled line INSIDE the compared range ([BH] 3000): INVALID" "$S/h_garb_inside.log" "$S/c_dmg7000.cmp"
hk H25 "INVALID INPUT" 3 "a well-formed key record in the damaged tail: still input" "$S/h_input_tail.log" "$S/c_dmg7000.cmp"
echo "--- ROW 2 (H): the REAL tools on the scratch captures (they refuse before any replay)"
export REFEXPORT_NEW="$CMP/refexport_new" REFEXPORT_XD="$CMP/refexport_xd" ORACLE="$CMP/oracle" TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
cp "$HCAP" "$S/h_oldid.log"
bash "$ROOT/tools/board_compare_exit.sh" "$S/h_oldid.log" "$ROM" "$SOTA" > "$S/real_refused_id.cmp" 2>&1
hk H21 "INVALID REFUSED" 3 "REAL board_compare_exit.sh: another build's capture (R0558's id 3ee7fce8 against the exporter's e884ae3e)" "$S/h_good.log" "$S/real_refused_id.cmp"
has "$(cat "$S/real_refused_id.cmp")" "REFUSED" && ok "H21 the real output: $(grep -m1 REFUSED "$S/real_refused_id.cmp" | cut -c1-150)" || bad "H21 real output: $(cat "$S/real_refused_id.cmp" | head -3)"
bash "$ROOT/tools/board_compare_exit.sh" "$S/h_wb13.log" "$ROM" "$SOTA" > "$S/real_refused_disk.cmp" 2>&1
has "$(cat "$S/real_refused_disk.cmp")" "REFUSED" && ok "H22 REAL board_compare_exit.sh on a capture of another diskette (the banner's id is the build's, the [BM] line is Wb13_1's): $(grep -m1 REFUSED "$S/real_refused_disk.cmp" | cut -c1-170)" || bad "H22 real output: $(head -3 "$S/real_refused_disk.cmp")"
echo "--- what the two rows CANNOT show (not injectable on the PC; said aloud)"
echo "  [NOTE] N1 input on the F row: the shipped image logs no [BI] line, so a key or a click during the F row cannot be told from the capture (the run sheet asks for none; State of the Art's picture and the capture's last frame are the only witnesses: a demo that ended early shows as SHORT)"
echo "  [NOTE] N2 how the picture and the sound looked and sounded: his eye and ear, not the reader"
echo "  [NOTE] N3 a board Oracle mismatch of REAL kind (the machine computing differently on the board): the reader maps the comparison's FAIL; the real mismatch is only ever found by the board (precedent R0586 X1-X4 ran machines for it; this Gate adds no machine change)"
echo "  [NOTE] N4 the receive path's damage lands where it lands: F reads it as DAMAGED (repeat), H as a cut of the coverage (PASS, PARTIAL) or INVALID if before any verdict"
[ "$rc" -eq 0 ] && echo "R0588 INJECTION: ALL CASES READ AS DECLARED" || echo "R0588 INJECTION: A CASE DID NOT READ AS DECLARED"
exit "$rc"
