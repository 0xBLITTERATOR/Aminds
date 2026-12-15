#!/usr/bin/env bash
#
# inject_sitting_r0590.sh - R0590 Gate 3, AT-1..AT-5, AT-7, AT-8, AT-10 (part), AT-11: every foreseen sitting failure injected on the PC and shown DISTINGUISHABLE before an image is delivered
# (his rule of 2026-11-25). R0588's inject_sitting_r0588.sh read, copy-adapted, not edited. The five rows: F (read_f_sota_r0590.py), H (read_h_sota_r0590.py and tools/board_compare_exit.sh), the
# three U rows (R0589's K reader) and the reading script (reading_r0590.sh) that joins them. Every case declares its verdict BEFORE the run (in this file, in the call).
# The base of the F cases is the COMMITTED fixture releases/R0589_Unpaced_Capacity/tests/target/fixtures/r0588_f_sota_capture.txt (R0588's real F capture, 55 windows t=5..275, NULs removed,
# sha256 pinned): its banner is replaced by the row's own (Gate 2 G9: logs/ is gitignored and absent in a clone). The H base is R0558's committed H capture. Each case is an edit of one of them in
# a scratch file (mk_case_r0590.py), never in place; the fixture is hashed before and after. No emulator is run (the two REAL-tool cases stop at a REFUSED before any replay, and run only
# with the comparison tools' directory given).
#   bash inject_sitting_r0590.sh [--f-only] [--cmp <build-r0590-cmp dir>] [--keep <dir>]     exit 0 iff every case reads as declared
#   --f-only: the F reader's cases only (the mutant runner); --cmp: also the two real board_compare cases (H21, H22); --keep: leave the scratch files in <dir> (else a private scratch is removed)
# Environment: R0590_F_READER (the reader under test, the mutant runner's copy) with AMINDS_K_READER_PATH.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
FONLY=0; CMP=""; KEEP=""
while [ $# -gt 0 ]; do case "$1" in --f-only) FONLY=1; shift;; --cmp) CMP="${2:-}"; shift 2;; --keep) KEEP="${2:-}"; shift 2;; *) echo "usage: see the header"; exit 4;; esac; done
export TMPDIR="${TMPDIR:-/tmp}"
if [ -n "${KEEP}" ]; then S="${KEEP}"; mkdir -p "${S}"; else S="$(mktemp -d "${TMPDIR}/r0590_inj.XXXXXX")"; trap 'python3 -I -B -c "import os,shutil,sys
p=os.path.realpath(sys.argv[1])
(os.path.basename(p).startswith(\"r0590_inj.\") and os.path.isdir(p)) and shutil.rmtree(p)" "${S}"' EXIT; fi
FR="${R0590_F_READER:-$HERE/read_f_sota_r0590.py}"; HR="$HERE/read_h_sota_r0590.py"; MK="$HERE/mk_case_r0590.py"; RD="$HERE/reading_r0590.sh"; TW="$HERE/check_twin_prefix_r0590.py"
R0589="$ROOT/releases/R0589_Unpaced_Capacity/tests/target"; KR="$R0589/read_k_unpaced_r0589.py"
FX="$R0589/fixtures/r0588_f_sota_capture.txt"; FXSHA=e88b7bfc68f90020b402ce046033f78f3391305a0eb8453f4277877333dd057a
HCAP="$ROOT/releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/r0558_h_wb13.log"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; SOTA="/home/francesco/Amiga_Floppy/State of the Art (Spaceballs).adf"
rc=0; npass=0; nfail=0
ok() { echo "  [PASS] $*"; npass=$((npass+1)); }; bad() { echo "  [FAIL] $*"; rc=1; nfail=$((nfail+1)); }
mk() { python3 -I -B "$MK" "$@"; }
fr() { local o r; o="$(python3 -I -B "$FR" "$@" 2>&1)"; r=$?; echo "$o"; echo "rc=$r"; }
has() { echo "$1" | grep -qF -- "$2"; }
[ "$(sha256sum "$FX" | cut -d' ' -f1)" = "$FXSHA" ] && ok "F0 the committed fixture is present at its pinned sha256 (e88b7bfc...)" || bad "F0 the fixture is not the pinned one"
python3 -I -B "$FR" --selftest > "$S/f_selftest.out" 2>&1 && ok "F0 read_f_sota_r0590.py --selftest: $(grep -c '\[PASS\]' "$S/f_selftest.out") checks, $(tail -1 "$S/f_selftest.out")" || bad "F0 read_f_sota_r0590.py --selftest"

echo "--- AT-1a, AT-1e: the good reading (R0588's real capture, re-bannered r0590-f); its figures were declared at Gate 1 (60.18 / 62.55 per 1000 on 12,230 fields, 736 and 765)"
mk keep "$FX" "$S/f_good.log"; o="$(fr "$S/f_good.log")"
{ has "$o" "F READING: VALID, bound holds (T1-T5)" && has "$o" "rc=0" && has "$o" "T4 HOLDS: never shown 736 of 12230 fields (60.18 per 1000)" && has "$o" "T5 HOLDS: repeated 765 of 12230 fields (62.55 per 1000)" \
  && has "$o" "T1 HOLDS" && has "$o" "T2 HOLDS" && has "$o" "T3 HOLDS" && has "$o" "hold 748 of the 12230 counted fields"; } \
    && ok "F1 the good capture: VALID rc 0, T1-T5 HOLD, never shown 736 of 12230 (60.18), repeated 765 (62.55), 748 counted fields past the end page printed" || bad "F1: $o"
echo "$o" | grep -E "^(summary|span|ratio:|health|LATE|DROPPED|T[1-5] |the bound)" | cut -c1-250 | sed 's/^/        /'
[ "$(echo "$o" | grep -c '^CAUSE')" = 1 ] && ok "F1b the cause sentence is printed once" || bad "F1b the cause sentence count"

echo "--- AT-1c: validity failures, each its own name, rc 3 (the row is repeated, never read)"
chk3() { local id="$1" want="$2" desc="$3"; shift 3; local o; o="$(fr "$@")"; has "$o" "INVALID $want" && has "$o" "rc=3" && has "$o" "F READING: INVALID (not read; the row is repeated)" && ok "$id $desc: INVALID $want (rc 3): $(echo "$o" | grep -m1 "^INVALID" | cut -c1-170)" || bad "$id $desc: $o"; }
mk cut-after "$FX" "$S/f_cut265.log" 265; chk3 F2 SHORT "a real capture cut at t=265 (AT-3a: valid under R0588's rule, now incomplete for t=30..270)" "$S/f_cut265.log"
mk cut-after "$FX" "$S/f_cut255.log" 255; chk3 F2b SHORT "a real capture cut at t=255" "$S/f_cut255.log"
mk cut-mid "$FX" "$S/f_cutmid.log" 150; chk3 F3 DAMAGED "a capture cut in the middle of the t=150 status line (the power-off or the receive path)" "$S/f_cutmid.log"
mk lose "$FX" "$S/f_lose.log" 150; chk3 F4 DAMAGED "the t=150 window lost" "$S/f_lose.log"
mk lose "$FX" "$S/f_lose5.log" 5; chk3 F4b DAMAGED "the first window lost (the first window is t=10, not 5)" "$S/f_lose5.log"
mk corrupt "$FX" "$S/f_corrupt.log" 150; chk3 F5 DAMAGED "one damaged byte in the aw block of the t=150 window (an aw block unparsed is a cut line)" "$S/f_corrupt.log"
mk reset "$FX" "$S/f_reset.log" 200; chk3 F6 DAMAGED "a reset in the run (t falls from 200 to 5)" "$S/f_reset.log"
mk setcum "$FX" "$S/f_cdropfall.log" 100 cdrop 0; chk3 F6b DAMAGED "the cumulative cdrop of one window set to 0 (a counter that falls, Gate 2 F7)" "$S/f_cdropfall.log"
mk setcum "$FX" "$S/f_frepfall.log" 100 frep 1; chk3 F6c DAMAGED "the cumulative frep of one window set to 1 (falls)" "$S/f_frepfall.log"
mk keep "$FX" "$S/f_old.log" --banner old; chk3 F7 WRONG-IMAGE "R0588's banner (r0588-f: the previous release's image on this release's row)" "$S/f_old.log"
mk keep "$FX" "$S/f_wb13.log" --banner wb13; chk3 F7b WRONG-IMAGE "another diskette (Wb13_1.adf) in the banner" "$S/f_wb13.log"
mk keep "$FX" "$S/f_hash.log" --banner hash; chk3 F7c WRONG-IMAGE "the hash image's banner (r0590-h)" "$S/f_hash.log"
mk keep "$FX" "$S/f_unp.log" --banner unp; chk3 F7d WRONG-IMAGE "an unpaced banner (unpaced=on) under the F name" "$S/f_unp.log"
mk keep "$FX" "$S/f_nobanner.log" --banner none; chk3 F8 NO-BANNER "no banner line" "$S/f_nobanner.log"
mk fatal "$FX" "$S/f_fatal.log" 200; chk3 F9 FATAL "a FATAL line at t=200" "$S/f_fatal.log"
mk flipref "$FX" "$S/f_flipref.log" 100; chk3 F10 NO-FLIP "a status line with flip: refused" "$S/f_flipref.log"
mk fliptorn "$FX" "$S/f_fliptorn.log" 100; chk3 F10b NO-FLIP "a status line with flip: torn" "$S/f_fliptorn.log"
mk cyc "$FX" "$S/f_slow.log" 7500000000; chk3 F11 BOOST-REFUSED "every window at 7.5e9 cycles (1.5 GHz: the firmware refused arm_boost or the config.txt was not the folder's)" "$S/f_slow.log"
mk fieldsall "$FX" "$S/f_nofields.log" 0; chk3 F12 NO-FIELDS "aw fields = 0 in every window (no denominator, not a division)" "$S/f_nofields.log"
mk usb "$FX" "$S/f_key.log" 100 kb rep 1; chk3 F13 INPUT "a keyboard report counter increased from t=100 (AT-3d)" "$S/f_key.log"
mk awset "$FX" "$S/f_host.log" 100 kbd_host 2; chk3 F13b INPUT "aw kbd_host increased from t=100 (a host key)" "$S/f_host.log"
mk awset "$FX" "$S/f_menu.log" 150 dm_opens 1; chk3 F13c INPUT "the F12 menu opened at t=150 (dm_opens)" "$S/f_menu.log"
mk usb "$FX" "$S/f_ptr.log" 120 pt rep 4; chk3 F13d INPUT "a mouse report counter increased from t=120" "$S/f_ptr.log"
mk torn-all "$FX" "$S/f_torn.log"; chk3 F13e INPUT "every USB snapshot torn: INPUT cannot be read (INPUT-UNREADABLE, Gate 3 decision D-F4)" "$S/f_torn.log"
mk usbdel "$FX" "$S/f_absent.log" kb rep; chk3 F13f INPUT "a counter (kb.rep) absent from the status block (reported as input, as the K reader does)" "$S/f_absent.log"
mk usb "$FX" "$S/f_first.log" 5 kb rep 3; o="$(fr "$S/f_first.log")"
{ has "$o" "rc=0" && has "$o" "NOTE the first window already shows kb.rep=3" && has "$o" "F READING: VALID"; } && ok "F13g a keyboard counter non-zero from t=5 and constant: NOT judged (rc 0), the NOTE is printed (a key held through boot is not seen)" || bad "F13g: $o"
mk awnofields "$FX" "$S/f_awzero.log" 100; o="$(fr "$S/f_awzero.log")"
{ has "$o" "rc=0" && has "$o" "windows with aw fields = 0 (lead not judged): 100" && has "$o" "F READING: VALID"; } && ok "F14 one window with aw fields = 0 and lead none: READ (rc 0), named, its lead not judged (Gate 3 decision D-F5)" || bad "F14: $o"
# the coverage boundary at the real capture: the last window at t=270 (frame 13,478) is the last that is needed
mk cut-after "$FX" "$S/f_edge270.log" 270; o="$(fr "$S/f_edge270.log")"; has "$o" "rc=0" && ok "F15 AT-3c a real capture cut after t=270 (frame 13,478 >= 13,020): VALID rc 0" || bad "F15: $o"
mk nul-boot "$FX" "$S/f_nulboot.log"; o="$(fr "$S/f_nulboot.log")"; { has "$o" "2 NUL byte(s) removed before reading" && has "$o" "rc=0"; } && ok "F16 NUL bytes in the banner line only: counted (2), VALID rc 0" || bad "F16: $o"
mk nul "$FX" "$S/f_nul.log" 150; o="$(fr "$S/f_nul.log")"; { has "$o" "3 NUL byte(s) removed before reading" && has "$o" "rc=0"; } && ok "F16b 3 NUL bytes inside the t=150 line: removed and counted (3); the line reads whole, VALID rc 0 (AT-1e)" || bad "F16b: $o"

echo "--- AT-1b: read failures, rc 1, each term alone, named with its figure"
chk1() { local id="$1" want="$2" desc="$3"; shift 3; local o; o="$(fr "$@")"; has "$o" "F READING: VALID, FAILS: $want" && has "$o" "rc=1" && ok "$id $desc: FAILS ($want), rc 1" || bad "$id $desc: $o"; }
mk ratio "$FX" "$S/f_r5.log" 5 99;   chk1 F20 "T1 ratio below 100 at t=5" "ratio 99 in the FIRST window (R0588 excused the first 30 s; the bound does not)" "$S/f_r5.log"
mk ratio "$FX" "$S/f_r20.log" 20 99; chk1 F21 "T1 ratio below 100 at t=20" "ratio 99 at t=20" "$S/f_r20.log"
mk ratio "$FX" "$S/f_r40.log" 40 99; chk1 F22 "T1 ratio below 100 at t=40" "ratio 99 at t=40" "$S/f_r40.log"
o="$(fr --ratio-from 30 "$S/f_r20.log")"; has "$o" "rc=0" && ok "F22b the same ratio 99 at t=20 with --ratio-from 30 (the option, never the default): VALID rc 0" || bad "F22b: $o"
mk thr "$FX" "$S/f_thr.log" 150 00000008; chk1 F23 "T2 throttled at t=150" "throttled 0x00000008 at t=150 (current bits)" "$S/f_thr.log"
mk thr "$FX" "$S/f_thr5.log" 5 00040000; chk1 F23b "T2 throttled at t=5" "throttled 0x00040000 (sticky bits) in the first window" "$S/f_thr5.log"
mk lead "$FX" "$S/f_l5001.log" 10 -5001; chk1 F24 "T3 lead_min_us below -5000 at t=10 (worst -5001)" "lead_min_us -5001 at t=10" "$S/f_l5001.log"
mk lead "$FX" "$S/f_l5001b.log" 5 -5001; chk1 F24b "T3 lead_min_us below -5000 at t=5 (worst -5001)" "lead_min_us -5001 in the FIRST window" "$S/f_l5001b.log"
mk lead "$FX" "$S/f_l5000.log" 10 -5000; o="$(fr "$S/f_l5000.log")"; { has "$o" "rc=0" && has "$o" "T3 HOLDS"; } && ok "F24c lead_min_us exactly -5000: T3 HOLDS, rc 0 (the boundary)" || bad "F24c: $o"
mk awlate "$FX" "$S/f_late.log" 100 1; o="$(fr "$S/f_late.log")"; { has "$o" "rc=0" && has "$o" "T3 HOLDS"; } && ok "F24d one strict aw late field with lead >= -5000: printed, does not fail T3 (rc 0)" || bad "F24d: $o"

echo "--- AT-2: the per-1000 bound on the real capture (12,230 counted fields: 978 = 79.97 holds; 979 = 80.05 fails; 980 = 80.13 fails). The base is the real capture with its drops frozen from t=10"
mk freeze "$FX" "$S/f_z.log" 10; o="$(fr "$S/f_z.log")"; { has "$o" "rc=0" && has "$o" "never shown 0 of 12230" && has "$o" "repeated 0 of 12230"; } && ok "F30 the zero-drop base (edited from the real one): VALID, never shown 0, repeated 0" || bad "F30: $o"
dropcase() { local id="$1" op="$2" t="$3" n="$4" want="$5" desc="$6" o; mk "$op" "$S/f_z.log" "$S/f_dc.log" "$t" "$n"; o="$(fr "$S/f_dc.log")"
    if [ "$want" = HOLDS ]; then { has "$o" "rc=0" && has "$o" "F READING: VALID, bound holds"; } && ok "$id $desc: HOLDS rc 0 ($(echo "$o" | grep -m1 -E '^T[45] ' | cut -c1-110))" || bad "$id $desc: $o"
    else { has "$o" "rc=1" && has "$o" "$want"; } && ok "$id $desc: FAILS rc 1 ($(echo "$o" | grep -m1 -E '^T[45] FAILS' | cut -c1-110))" || bad "$id $desc: $o"; fi; }
dropcase F31 cdrop 100 978 HOLDS "AT-2a never shown 978 of 12,230 (79.97)"
dropcase F32 cdrop 100 979 "T4 never shown 979 of 12230 fields (80.05 per 1000) > 80" "AT-2b never shown 979 (80.05), the integer 979000 > 978400"
dropcase F33 fdrop 100 980 "T4 never shown 980 of 12230 fields (80.13 per 1000) > 80" "AT-2b never shown 980 (80.13) by fdrop alone (cdrop + fdrop are summed)"
dropcase F34 frep 100 978 HOLDS "AT-2a repeated 978 (79.97)"
dropcase F35 frep 100 979 "T5 repeated 979 of 12230 fields (80.05 per 1000) > 80" "AT-2b repeated 979 (80.05)"
dropcase F36 frep 100 980 "T5 repeated 980 of 12230 fields (80.13 per 1000) > 80" "AT-2b repeated 980 (80.13)"
echo "--- AT-2c, G1: the span t = 30..270 (the t=30 and t=270 windows counted, t=25 and t=275 not)"
dropcase F37 cdrop 25 5000 HOLDS "5,000 drops at t=25 (before the span): not counted"
dropcase F38 cdrop 30 979 "T4 never shown 979 of 12230" "979 drops at t=30 (the first counted window)"
dropcase F39 cdrop 270 979 "T4 never shown 979 of 12230" "979 drops at t=270 (the last counted window, G1)"
dropcase F40 cdrop 275 100000 HOLDS "100,000 drops at t=275 (past the span): printed, not counted"
o="$(fr "$S/f_dc.log")"; has "$o" "275" && ok "F40b the t=275 window is printed in the table (not counted: no '*')" || bad "F40b"
echo "--- the order of the two files: the original capture is never modified"
[ "$(sha256sum "$FX" | cut -d' ' -f1)" = "$FXSHA" ] && ok "F41 AT-1e the fixture's sha256 is unchanged after every case" || bad "F41 the fixture changed"
o="$(fr "$S/no_such_file.log")"; has "$o" "rc=2" && ok "F42 AT-1d an unreadable file: rc 2" || bad "F42: $o"
o="$(fr)"; has "$o" "rc=4" && ok "F43 AT-1d no argument: rc 4 (usage)" || bad "F43: $o"
o="$(fr --ratio-from x "$S/f_good.log")"; has "$o" "rc=4" && ok "F43b a bad --ratio-from: rc 4" || bad "F43b: $o"

echo "--- AT-5: the twin-prefix check (check_twin_prefix_r0590.py)"
python3 -I -B - "$R0589" "$FX" "$S" <<'PY'
import importlib.util, sys
spec = importlib.util.spec_from_file_location("ik", sys.argv[1] + "/inject_k_r0589.py"); ik = importlib.util.module_from_spec(spec); spec.loader.exec_module(ik)
B = ik.base_lines(); G = ik.unpace(B); S = sys.argv[3]
w = lambda n, L: open(S + "/" + n, "w", encoding="latin-1").write("\n".join(L))
w("u_sota.log", G)
w("u_sota_wrongpfx.log", [l.replace("r0590-u-sota [", "r0588-u-sota [") for l in G])
w("u_sota_color00.log", [l.replace(" color00=$0000 ratio=", " color00=$00F0 ratio=", 1) if l.startswith("[R0449 KS] t=50s ") else l for l in G])
CAP = ik.CAP
w("u_capricorn.log", [l.replace("r0590-u-sota [", "r0590-u-capricorn [").replace(CAP, "Capricorn One (Cydonia).adf") for l in ik.stop_after(G, 205)])
w("u_wb13.log", [l.replace("r0590-u-sota [", "r0590-u-wb13 [").replace(CAP, "Wb13_1.adf") for l in ik.stop_after(G, 200)])
PY
[ "$FONLY" = 1 ] && { echo "(--f-only: the F reader's cases only)"; [ "$rc" -eq 0 ] && echo "R0590 INJECTION (F): ALL CASES READ AS DECLARED ($npass)" || echo "R0590 INJECTION (F): A CASE DID NOT READ AS DECLARED ($nfail)"; exit "$rc"; }
tw() { local o r; o="$(python3 -I -B "$TW" "$@" 2>&1)"; r=$?; echo "$o"; echo "rc=$r"; }
o="$(tw "$S/f_good.log" "$S/u_sota.log")"; { has "$o" "rc=0" && has "$o" "TWIN-PREFIX OK: r0590-f with r0590-u-sota"; } && ok "T1 the twin of the same prefix (r0590-f with r0590-u-sota): accepted, rc 0" || bad "T1: $o"
FOLD="$S/f_old_banner_twin.log"; python3 -I -B "$MK" keep "$FX" "$FOLD" --banner old
o="$(tw "$FOLD" "$S/u_sota.log")"; { has "$o" "rc=1" && has "$o" "TWIN OF ANOTHER BUILD" && has "$o" "the K reader is not called"; } && ok "T2 R0588's F capture (r0588-f) as the twin of a synthetic r0590-u-sota capture: TWIN OF ANOTHER BUILD, rc 1, the K reader not called" || bad "T2: $o"
o="$(python3 -I -B "$KR" --title sota --commit c0ffee --twin "$FOLD" "$S/u_sota.log" 2>&1 | tail -3)"; has "$o" "K READING: VALID" && ok "T2b contrast: R0589's K reader ALONE accepts that twin of another release (the gap the check closes; Gate 0 section 9.4)" || bad "T2b: $o"
o="$(tw "$S/f_good.log" "$S/u_sota_wrongpfx.log")"; { has "$o" "rc=1" && has "$o" "TWIN OF ANOTHER BUILD"; } && ok "T3 the U-sota capture of another prefix (r0588-u-sota) with the r0590-f twin: TWIN OF ANOTHER BUILD, rc 1" || bad "T3: $o"
o="$(tw "$S/f_good.log" "$S/f_good.log")"; has "$o" "rc=3" && ok "T4 two F captures (no U banner): rc 3" || bad "T4: $o"
o="$(python3 -I -B "$KR" --title sota --commit c0ffee --twin "$S/f_good.log" "$S/u_sota_color00.log" 2>&1)"; r=$?; { [ "$r" = 1 ] && has "$o" "1 DIFFER: t=50: color00"; } && ok "T5 a twin that differs at ONE t (color00 at t=50): the K reader lists the t, exit 1" || bad "T5: rc $r $o"

echo "--- ROW 2 (H): the board Oracle on State of the Art, read_h_sota_r0590.py (R0588's cases carried, names changed)"
python3 -I -B "$HR" --selftest "$HCAP" > "$S/h_selftest.out" 2>&1 && ok "H0 read_h_sota_r0590.py --selftest: $(tail -1 "$S/h_selftest.out")" || bad "H0 read_h_sota_r0590.py --selftest"
python3 -I -B - "$HCAP" "$S/h_good.log" "$MK" <<'PY'
import re, sys
src = open(sys.argv[1], "rb").read().decode("latin-1")
mk = open(sys.argv[3]).read()
ban = re.search(r'"hash": "([^"]*)"', mk).group(1)
src = re.sub(r"=== Aminds IMAGE: r0558-bench-h \[[^\n]*?\] ===", lambda m: ban, src, count=1)
open(sys.argv[2], "wb").write(src.encode("latin-1"))
PY
grep -a -c "=== Aminds IMAGE: r0590-h" "$S/h_good.log" | grep -qx 1 && ok "H0 the good H capture: R0558's committed capture, banner replaced by the row's own (r0590-h, State of the Art, board-hash=on)" || bad "H0 the banner was not replaced"
python3 -I -B - "$S/h_good.log" "$S" <<'PY'
import sys
t = open(sys.argv[1], "rb").read().decode("latin-1"); S = sys.argv[2]
b = [l for l in t.split("\n") if "=== Aminds IMAGE" in l][0]
open(S + "/h_fbanner.log", "wb").write(t.replace(b, b.replace("r0590-h", "r0590-f").replace("board-hash=on", "flip-core=on")).encode("latin-1"))
open(S + "/h_oldrel.log", "wb").write(t.replace(b, b.replace("r0590-h", "r0588-h")).encode("latin-1"))
open(S + "/h_wb13.log", "wb").write(t.replace(b, b.replace("State of the Art (Spaceballs)", "Wb13_1")).encode("latin-1"))
open(S + "/h_nobanner.log", "wb").write(t.replace(b + "\n", "").encode("latin-1"))
bh = t.split("\n"); idx = [i for i, l in enumerate(bh) if l.startswith("[BH] ")]
i = idx[len(idx) // 2]
open(S + "/h_key.log", "wb").write("\n".join(bh[:i] + ["[BI] 3:1 key make 69"] + bh[i:]).encode("latin-1"))
open(S + "/h_click.log", "wb").write("\n".join(bh[:i] + ["[BI] 3:1 mouse btn 1"] + bh[i:]).encode("latin-1"))
open(S + "/h_keystatus.log", "wb").write("\n".join(bh[:idx[0]] + ["[BI] 0:14 key status 1"] + bh[idx[0]:]).encode("latin-1"))
open(S + "/h_bk.log", "wb").write("\n".join(bh[:i] + ["[BK] 0 x"] + bh[i:]).encode("latin-1"))
PY
cm() { local f="$S/$1.cmp"; local n="$2" e="$3"; shift 3; { for l in "$@"; do echo "$l"; done; [ "$n" != none ] && echo "PASS over $n fields"; [ "$e" != none ] && echo "EXIT $e"; } > "$f"; }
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
hk H4 "PASS: PASS over 3100 fields" 0 "exactly the floor 3,100 (G5)" "$S/h_good.log" "$S/c_floor.cmp"
hk H5 "INVALID SHORT" 3 "3,099 fields (one under the floor, G5)" "$S/h_good.log" "$S/c_short.cmp"
hk H5b "COVERAGE PARTIAL: 12769 of 12770" 0 "12,769 fields: PARTIAL by one field (G5)" "$S/h_good.log" "$S/c_12769.cmp"
hk H5c "COVERAGE FULL: 12770 >= 12770" 0 "12,770 fields: FULL (G5)" "$S/h_good.log" "$S/c_12770.cmp"
hk H6 "INVALID SHORT: PASS over 12769 fields, 12770 required" 3 "--need 12770: 12,769 is SHORT" --need 12770 "$S/h_good.log" "$S/c_12769.cmp"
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
hk H20b "INVALID WRONG-IMAGE" 3 "R0588's H banner (r0588-h): the previous release's image on this release's row" "$S/h_oldrel.log" "$S/c_full.cmp"
echo "--- ROW 2 (H): a garbled [BI] line against the compared range (R0588's H23-H25)"
python3 -I -B - "$S/h_good.log" "$S" <<'PY'
import sys
t = open(sys.argv[1], "rb").read().decode("latin-1").split("\n"); S = sys.argv[2]
at = {int(l.split()[1]): i for i, l in enumerate(t) if l.startswith("[BH] ") and l.split()[1].isdigit()}
tail, inside = at[7000], at[3000]
w = lambda n, ins, pos: open(S + "/" + n, "wb").write("\n".join(t[:pos + 1] + ins + t[pos + 1:]).encode("latin-1"))
w("h_garb_tail.log", ["[BI] 609136dcad"], tail)
w("h_garb_inside.log", ["[BI] 609136dcad"], inside)
w("h_input_tail.log", ["[BI] 7005:1 key make 69"], tail)
PY
cm c_dmg7000 7000 3 "DAMAGED at field 7000: index 7004 where 7000 was due - fields 0..6999 compared"
hk H23 "1 garbled [BI] line in the damaged tail, not counted as input" 0 "a garbled [BI] line after the last compared field: PASS, the note said" "$S/h_garb_tail.log" "$S/c_dmg7000.cmp"
hk H24 "INVALID DAMAGED: 1 garbled [BI] line(s) inside the compared range" 3 "the same garbled line INSIDE the compared range: INVALID" "$S/h_garb_inside.log" "$S/c_dmg7000.cmp"
hk H25 "INVALID INPUT" 3 "a well-formed key record in the damaged tail: still input" "$S/h_input_tail.log" "$S/c_dmg7000.cmp"
echo "--- ROW 2 (H): the REAL tools on the scratch captures (they refuse before any replay)"
if [ -n "$CMP" ] && [ -x "$CMP/refexport_new" ]; then
    export REFEXPORT_NEW="$CMP/refexport_new" REFEXPORT_XD="$CMP/refexport_xd" ORACLE="$CMP/oracle"
    cp "$HCAP" "$S/h_oldid.log"
    bash "$ROOT/tools/board_compare_exit.sh" "$S/h_oldid.log" "$ROM" "$SOTA" > "$S/real_refused_id.cmp" 2>&1
    hk H21 "INVALID REFUSED" 3 "REAL board_compare_exit.sh: another build's capture (R0558's id against this build's exporter)" "$S/h_good.log" "$S/real_refused_id.cmp"
    has "$(cat "$S/real_refused_id.cmp")" "REFUSED" && ok "H21b the real output: $(grep -m1 REFUSED "$S/real_refused_id.cmp" | cut -c1-150)" || bad "H21b real output: $(head -3 "$S/real_refused_id.cmp")"
    bash "$ROOT/tools/board_compare_exit.sh" "$S/h_wb13.log" "$ROM" "$SOTA" > "$S/real_refused_disk.cmp" 2>&1
    has "$(cat "$S/real_refused_disk.cmp")" "REFUSED" && ok "H22 REAL board_compare_exit.sh on a capture of another diskette: $(grep -m1 REFUSED "$S/real_refused_disk.cmp" | cut -c1-170)" || bad "H22 real output: $(head -3 "$S/real_refused_disk.cmp")"
else echo "  [SKIP] H21, H22: no --cmp directory (the real board_compare cases run at Gate 3 against the images' own exporters; the verify chain does not build them)"; fi

echo "--- AT-8: the U rows through the K reader (R0589's own injector, carried, then this release's captures' shapes)"
python3 -I -B "$R0589/inject_k_r0589.py" --quiet > "$S/k_inject.out" 2>&1 && ok "K0 R0589's inject_k_r0589.py: $(tail -1 "$S/k_inject.out")" || bad "K0 inject_k_r0589.py: $(tail -3 "$S/k_inject.out")"
kc() { local id="$1" title="$2" want="$3" code="$4" desc="$5" f="$6" o r; o="$(python3 -I -B "$KR" --title "$title" --commit c0ffee "$f" 2>&1)"; r=$?; { [ "$r" = "$code" ] && has "$o" "$want"; } && ok "$id $desc: $want (rc $code)" || bad "$id $desc: rc $r $(echo "$o" | tail -2)"; }
kc K1 sota "K READING: VALID" 0 "the State of the Art U capture of this release's shape (r0590-u-sota)" "$S/u_sota.log"
kc K2 capricorn "K READING: VALID" 0 "the Capricorn One U capture, stop at t=205" "$S/u_capricorn.log"
kc K3 wb13 "K READING: VALID" 0 "the Workbench 1.3 U capture, stop at t=200" "$S/u_wb13.log"
kc K4 sota "INVALID WRONG-IMAGE" 3 "the Capricorn One diskette's capture read as --title sota" "$S/u_capricorn.log"
kc K5 sota "INVALID WRONG-IMAGE" 3 "the Workbench 1.3 diskette's capture read as --title sota" "$S/u_wb13.log"
kc K6 capricorn "INVALID WRONG-IMAGE" 3 "the State of the Art capture read as --title capricorn" "$S/u_sota.log"

echo "--- AT-11: the reading script end to end (reading_r0590.sh) on declared captures"
mkdir -p "$S/rd_ok" "$S/rd_short" "$S/rd_r1" "$S/rd_pfx"
for d in rd_ok rd_short rd_r1 rd_pfx; do cp "$S/h_good.log" "$S/$d/r0590_h_sota.log"; cp "$S/c_full.cmp" "$S/$d/r0590_h_sota.cmp.out"; cp "$S/u_capricorn.log" "$S/$d/r0590_u_capricorn.log"; cp "$S/u_wb13.log" "$S/$d/r0590_u_wb13.log"; done
cp "$S/f_good.log" "$S/rd_ok/r0590_f_sota.log"; cp "$S/u_sota.log" "$S/rd_ok/r0590_u_sota.log"
cp "$S/f_cut265.log" "$S/rd_short/r0590_f_sota.log"; cp "$S/u_sota.log" "$S/rd_short/r0590_u_sota.log"
cp "$S/f_r5.log" "$S/rd_r1/r0590_f_sota.log"; cp "$S/u_sota.log" "$S/rd_r1/r0590_u_sota.log"
cp "$S/f_good.log" "$S/rd_pfx/r0590_f_sota.log"; cp "$S/u_sota_wrongpfx.log" "$S/rd_pfx/r0590_u_sota.log"
mkdir -p "$S/at2b"; for t in sota capricorn wb13; do echo "AT-2b: 40 functions compared (normalised); differing: ['handle_move_generic.lto_priv.0'] (a synthetic line of this test, not a measurement); only in ON: none; only in OFF: none" > "$S/at2b/$t.elf_at2.txt"; done
rr() { local d="$1"; shift; local o r; o="$(bash "$RD" --commit c0ffee0 --logs "$S/$d" --at2b-evidence "$S/at2b" "$@" 2>&1)"; r=$?; echo "$o"; echo "rc=$r"; }
o="$(rr rd_ok)"
{ has "$o" "rc=0" && has "$o" "CLAUSE F: VALID, the bound holds (T1-T5)" && has "$o" "CLAUSE C: the Oracle PASSES" && has "$o" "CLAUSE K: three U rows VALID and RECORDED" && has "$o" "TWIN-PREFIX OK" \
  && has "$o" "TWIN (AU-8): 55 common windows compared" && has "$o" "all equal" && has "$o" "R0590 READING: exit 0"; } \
    && ok "R1 all five rows valid: exit 0, the three clause lines, the twin prefix OK and the twin equal over 55 windows" || bad "R1: $(echo "$o" | tail -12)"
a="$(echo "$o" | grep -n -m1 '^--- (1)' | cut -d: -f1)"; b="$(echo "$o" | grep -n -m1 '^--- (2)' | cut -d: -f1)"; c="$(echo "$o" | grep -n -m1 '^--- (3)' | cut -d: -f1)"; d4="$(echo "$o" | grep -n -m1 '^--- (4)' | cut -d: -f1)"
e="$(echo "$o" | grep -n -m1 '^--- (5)' | cut -d: -f1)"; f6="$(echo "$o" | grep -n -m1 '^--- (6)' | cut -d: -f1)"; g="$(echo "$o" | grep -n -m1 '^--- (7)' | cut -d: -f1)"; h8="$(echo "$o" | grep -n -m1 '^--- (8)' | cut -d: -f1)"
[ -n "$a" ] && [ "$a" -lt "$b" ] && [ "$b" -lt "$c" ] && [ "$c" -lt "$d4" ] && [ "$d4" -lt "$e" ] && [ "$e" -lt "$f6" ] && [ "$f6" -lt "$g" ] && [ "$g" -lt "$h8" ] && ok "R1b the order: F, calibrate, H, K sota with the twin, K capricorn, K wb13, AT-2b, the fixed sentences" || bad "R1b the order"
has "$o" "handle_move_generic.lto_priv.0" && has "$o" "the sources disagree on the rest of the" && ok "R1c the AT-2b statement is printed as R0589 recorded it, with the disagreement of the sources, not asserted as a count; the evidence lines are printed" || bad "R1c AT-2b"
[ "$(echo "$o" | grep -c '^R-UNP-LAYOUT')" = 1 ] && [ "$(echo "$o" | grep -c '^CAUSE')" = 1 ] && ok "R1d the R-UNP-LAYOUT sentence and the cause sentence are each printed once" || bad "R1d sentences: $(echo "$o" | grep -c '^R-UNP-LAYOUT') / $(echo "$o" | grep -c '^CAUSE')"
has "$o" "never shown 736 of 12230 fields (60.18 per 1000)" && has "$o" "repeated 765 of 12230 fields (62.55 per 1000)" && ok "R1e the re-bannered R0588 capture reads VALID with T1-T5 holding: never shown 60.18, repeated 62.55 per 1000 (declared at Gate 1, before the run)" || bad "R1e figures"
o="$(rr rd_short)"
{ has "$o" "rc=3" && has "$o" "INVALID SHORT" && has "$o" "NOT READ: the F capture is INVALID or unreadable (rc 3); the calibration rests on it" && has "$o" "NOT READ: the K reader's twin is the F capture" \
  && has "$o" "CLAUSE C: the Oracle PASSES" && has "$o" "CAPACITY (capricorn)" && has "$o" "CAPACITY (wb13)"; } \
    && ok "R2 (F11 a) the F capture INVALID (SHORT): the calibration and the State of the Art twin are NOT READ, H, Capricorn One and Workbench 1.3 are still read; exit 3" || bad "R2: $(echo "$o" | tail -14)"
o="$(rr rd_r1)"
{ has "$o" "rc=1" && has "$o" "F READING: VALID, FAILS: T1 ratio below 100 at t=5" && has "$o" "CLAUSE F: VALID, a term FAILS" && has "$o" "CLAUSE K: three U rows VALID and RECORDED" && has "$o" "TWIN (AU-8): 55 common windows compared" && has "$o" "R0590 READING: exit 1"; } \
    && ok "R3 (F11 b) the F reader rc 1 (ratio 99 at t=5): a finding, the script CONTINUES (calibration, twin and the other rows read), exit 1" || bad "R3: $(echo "$o" | tail -14)"
o="$(rr rd_pfx)"
{ has "$o" "rc=1" && has "$o" "TWIN OF ANOTHER BUILD" && has "$o" "the K reader is NOT called" && has "$o" "CAPACITY (capricorn)"; } \
    && ok "R4 (AT-5) a U-sota capture of another prefix: TWIN OF ANOTHER BUILD, the K reader NOT called for it, the other rows still read, exit 1" || bad "R4: $(echo "$o" | tail -12)"
rm -f "$S/rd_ok/r0590_h_sota.cmp.out"
o="$(rr rd_ok)"; { has "$o" "rc=3" && has "$o" "NOT READ: no comparison output" && has "$o" "CLAUSE F: VALID, the bound holds"; } && ok "R5 no H comparison output: the H row NOT READ (exit 3), the other rows read" || bad "R5: $(echo "$o" | tail -8)"
o="$(bash "$RD" 2>&1)"; r=$?; [ "$r" = 4 ] && ok "R6 no arguments: usage, exit 4" || bad "R6: rc $r"

echo "--- AT-6c: the delivery guard's own selftest (the guard on the images is run on the built images, check_images_r0590.sh)"
bash "$R0589/check_not_shipped_r0589.sh" --selftest > "$S/guard_selftest.out" 2>&1 && ok "G0 check_not_shipped_r0589.sh --selftest: $(tail -1 "$S/guard_selftest.out")" || bad "G0 the guard's selftest"

echo "--- what the rows CANNOT show on the PC (stated, not injected)"
echo "  [NOTE] N1 a key pressed during row 1 that reaches no counter at once (the counters are the witnesses; a key held through boot is printed as a NOTE, not judged)"
echo "  [NOTE] N2 how the picture and the sound look and sound: his eye and ear, not a reader"
echo "  [NOTE] N3 a real Oracle mismatch of the board (only ever the H row's FAIL); N4 the receive path's damage lands where it lands (F: DAMAGED, repeat once; H: a cut of the coverage or INVALID)"
echo "  [NOTE] N5 the board's thermal behaviour of the U images (a throttle is named THROTTLED by the K reader; not measured on this board before the sitting)"
echo "  [NOTE] N6 what the demo does past the white page on the board is not on record; the F row's windows past t=270 show it, printed and not counted"
[ "$rc" -eq 0 ] && echo "R0590 INJECTION: ALL CASES READ AS DECLARED ($npass PASS)" || echo "R0590 INJECTION: A CASE DID NOT READ AS DECLARED ($nfail FAIL, $npass PASS)"
exit "$rc"
