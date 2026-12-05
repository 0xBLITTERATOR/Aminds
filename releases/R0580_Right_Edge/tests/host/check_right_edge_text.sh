#!/usr/bin/env bash
# R0580 (ADR-0037 A3, ADR-0038 A1, ADR-0054 A2; RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)") - T-TEXT and T-SPELL,
# specs/right_edge.txt RE-9.1, RE-3.4, RE-7.2, 7.4: THE RULE'S TEXT IN BOTH TREES, R0563's check_ipl_text.sh shape. Comment-blind where it
# reads code (gcc -fpreprocessed -dD -E strips comments; an empty strip fails). The trees are the machine (src/machine/am_denise.c,
# include/aminds/am_denise.h) and the Frozen Reference (reference/src/machine/am_chipset.c, reference/include/aminds/am_chipset.h).
# NORMALISATION (the declared differences, RE-9.1): the field access path "den->" / "chipset->" -> "X->"; the parameter "am_denise_t *den" /
# "am_chipset_t *chipset" -> "T *X"; the bare argument "den" / "chipset" -> "X"; and, in den_window only, the vertical call's name:
# "am_den_vertical_open(X->diwstrt, X->diwstop, (uint16_t)vpos)" (machine) and "bpl_vertical_open(X, (uint16_t)vpos)" (Reference) both -> "V".
# In den_quiet_run one more pre-existing difference is declared: COLOR00 is "den->colour[0]" in the machine and "chipset->den_color[0]" in the
# Reference (R0518's names, not R0580's).
# What it holds:
#   (1) the rotation and the latch, in order: the hpos == 0 block ends with "X->den_vprev = X->den_vlast;", immediately followed by the
#       den_window call and "X->den_vlast = (uint8_t)vertical_open;" - in the Reference (RM33, RM34). [REVISION 5.3 (Gate 3 round 2, RE-L.5, his
#       answer of 2026-12-05 "ok a alleggerisci", docs/gate4/risposte_costo.md): in the MACHINE the rotation copy still closes the hpos == 0 block
#       (once), and the den_window call with the latch right after it stands once, as the first statements of the branch that runs step 4 -
#       "if (hpos < *ws_until) { win_pair = *ws_pair; } else { den_window(...); X->den_vlast = (uint8_t)vertical_open;" (the window's span,
#       ws_until and ws_pair);]
#   (2) den_tick's step 4, from "p = ..." to "in_window = ...;", equal in both trees after normalisation, and holding the counter, the
#       clear, the two equalities, the vertical select and the gate (the rule's equalities, RE-9.1); [REVISION 5.3: in the machine the text
#       stands, word for word, in the loop over the period pairs "for (q = 0u; q < 4u; q += 2u) {", which precedes it, once;]
#  (2b) REVISION 5.3: the machine's select form and its span, each statement exactly once, in this order: the counter's offset "koff = (hpos ==
#       0u) ? 454u : 0u;"; the span's select "if (hpos < *ws_until) { win_pair = *ws_pair; } else {"; the den_window call and the latch; the pair
#       loop's header; step 4 (2); the pair's bit "win_pair |= (in_window ? 1u : 0u) << (q >> 1);"; the next span's end and value "*ws_pair =
#       (vnext && X->den_hdiw != 0u && X->den_pgate != 0u) ? 3u : 0u; *ws_until = e;"; the period loop; and in it "c = (uint16_t)(p + koff);
#       in_window = (int)((win_pair >> (q >> 1)) & 1u);". The span's plumbing: den_replay_range declares "unsigned ws_until = 0u, ws_pair = 0u;"
#       once, hands "&ws_until" to each of its three den_apply_entry calls and "&ws_until, &ws_pair" to den_tick; den_apply_entry ends the span ("*ws_until = 0u;")
#       six times - DIWSTRT, DIWSTOP, both resets, and the BPL1DAT load and the landing each under "if (X->den_pgate == 0u)". The Reference holds
#       none of win_pair, koff, ws_until, ws_pair, den_wspan_t (it keeps the per-period form, the oracle side of T-STEP-EQ and T-REPLAY-EQ); the T-SPELL
#       scan (9) covers the select form and the span;
#       [F-R2-9, Gate 3 round 2, 2026-12-05: the span is two scalar words, not a struct (R0524's observation check, row 7, R2, admits no
#       receiver ws in am_denise.c). Was: "ws->until", "ws->pair", "den_wspan_t ws = { 0u, 0u };", "&ws.until", "&ws".]
#   (3) den_window equal in both trees after normalisation (the vertical call's name declared);
#   (4) the sprite match: "if (X->spr_armed[n] != 0u && c == hstart)" exactly once per tree, and den_sprites called with c (RE-4.1);
#   (5) den_qr_seg equal in both trees; den_quiet_run equal in both trees after normalisation (COLOR00's name declared);
#   (6) O(1) (RE-7.2, 7.2): no for/while/do in den_quiet_run or den_qr_seg, in either tree;
#   (7) the reset: am_denise_reset (machine) and am_chipset_reset (Reference) each assign the four bytes 0, each exactly once;
#   (8) den_load_words sets the gate ("X->den_pgate = 1u;") exactly once, in both trees;
#   (9) T-SPELL (RE-3.4): "#define AM_DEN_PICTURE_END_P" exactly once per tree (the machine's include/aminds/am_denise.h, the Reference's
#       reference/include/aminds/am_chipset.h) and nowhere else in src/, include/, reference/src, reference/include; and no bare integer
#       literal compared against p, c, or a quiet-run position (a, b, lo, hi, e1, e2, cur, hstart, hstop) in den_tick's step 4,
#       den_qr_seg or den_quiet_run (the regex is printed);
#  (10) tests/check_display_window_spelling.sh runs and passes, unchanged.
#   usage: check_right_edge_text.sh [root]   (default: this checkout)
set -u
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)}"
M="$ROOT/src/machine/am_denise.c"
R="$ROOT/reference/src/machine/am_chipset.c"
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] *** T-TEXT $1"; fail=1; }
strip() { gcc -fpreprocessed -dD -E -P -x c "$1" 2>/dev/null | grep -v '^#'; }
body() {  # <file> <function name>: the comment-stripped definition, whitespace collapsed, normalised
    strip "$1" | python3 -I -c '
import sys, re
t = sys.stdin.read(); name = sys.argv[1]
m = re.search(r"\b" + re.escape(name) + r"\s*\([^;{]*\)\s*\{", t)
if not m: sys.exit(1)
i = m.end(); d = 1
while d and i < len(t):
    d += {"{": 1, "}": -1}.get(t[i], 0); i += 1
s = re.sub(r"\s+", " ", t[m.start():i])
s = s.replace("am_den_vertical_open(den->diwstrt, den->diwstop, (uint16_t)vpos)", "V").replace("bpl_vertical_open(chipset, (uint16_t)vpos)", "V")
s = s.replace("den->colour[0]", "COLOR00").replace("chipset->den_color[0]", "COLOR00")
s = s.replace("am_denise_t *den", "T *X").replace("am_chipset_t *chipset", "T *X")
s = re.sub(r"\b(den|chipset)->", "X->", s)
s = re.sub(r"\b(den|chipset)\b(?=\s*[,)])", "X", s)
print(s)' "$2"
}
for f in "$M" "$R"; do [ -n "$(strip "$f")" ] || bad "the comment strip of $f is empty"; done

TM=$(body "$M" den_tick); TR=$(body "$R" den_tick)
[ -n "$TM" ] && [ -n "$TR" ] || bad "den_tick not found in a tree"
# (1)
ROT='X->den_vprev = X->den_vlast; } den_window(X, vpos, &hstart, &hstop, &vertical_open); X->den_vlast = (uint8_t)vertical_open;'
n=$(grep -oF "$ROT" <<<"$TR" | wc -l)
[ "$n" = 1 ] && ok "(1) reference: the rotation copy closes the hpos == 0 block, then den_window, then the latch (once)" || bad "(1) reference: the rotation/latch sequence found $n times (want 1)"
# REVISION 5.3 (round 2): the machine's rotation, and its den_window and latch as the first statements of the step-4 branch
ROTM='X->den_line_vpos = (uint16_t)vpos; X->den_vprev = X->den_vlast; }'
LATM='if (hpos < *ws_until) { win_pair = *ws_pair; } else { den_window(X, vpos, &hstart, &hstop, &vertical_open); X->den_vlast = (uint8_t)vertical_open;'
n1=$(grep -oF "$ROTM" <<<"$TM" | wc -l); n2=$(grep -oF "$LATM" <<<"$TM" | wc -l); n3=$(grep -oF 'den_window(X, vpos, &hstart, &hstop, &vertical_open);' <<<"$TM" | wc -l); n4=$(grep -oF 'X->den_vlast = ' <<<"$TM" | wc -l)
[ "$n1" = 1 ] && [ "$n2" = 1 ] && [ "$n3" = 1 ] && [ "$n4" = 1 ] && ok "(1) machine: the rotation copy closes the hpos == 0 block; den_window and the latch open the step-4 branch (each once)" \
    || bad "(1) machine: rotation $n1, span branch with den_window and latch $n2, den_window calls $n3, latch stores $n4 (want 1, 1, 1, 1)"
# (2)
step4() { python3 -I -c '
import sys
t = sys.stdin.read(); a = t.find("p = (uint16_t)(2u * hpos"); b = t.find("in_window = (", a); e = t.find(";", b)
print(t[a:e + 1] if a >= 0 and b > a else "")'; }
SM=$(step4 <<<"$TM"); SR=$(step4 <<<"$TR")
if [ -n "$SM" ] && [ "$SM" = "$SR" ]; then ok "(2) den_tick's step 4 is the same text in both trees"; else bad "(2) den_tick's step 4 differs between the trees or is absent"; fi
# (2b) REVISION 5.3 (round 2): the machine's select form and the window's span
PAIR='for (q = 0u; q < 4u; q += 2u) {'
F1='koff = (hpos == 0u) ? 454u : 0u;'
F2='if (hpos < *ws_until) { win_pair = *ws_pair; } else {'
F3='win_pair |= (in_window ? 1u : 0u) << (q >> 1);'
F4='*ws_pair = (vnext && X->den_hdiw != 0u && X->den_pgate != 0u) ? 3u : 0u; *ws_until = e;'
F5='c = (uint16_t)(p + koff); in_window = (int)((win_pair >> (q >> 1)) & 1u);'
for frag in "$PAIR" "$F1" "$F2" "$F3" "$F4" "$F5"; do
    n=$(grep -oF "$frag" <<<"$TM" | wc -l)
    [ "$n" = 1 ] && ok "(2b) the machine's den_tick holds once: $frag" || bad "(2b) the machine's den_tick lacks (or repeats) $frag ($n)"
done
python3 -I -c '
import sys
t, pair, f1, f2, f3, f4, f5 = sys.argv[1:8]
o = [t.find(f1), t.find(f2), t.find("den_window(X, vpos"), t.find(pair), t.find("p = (uint16_t)(2u * hpos"), t.find(f3), t.find(f4), t.find("for (q = 0u; q < 4u; q++) {"), t.find(f5)]
sys.exit(0 if all(x >= 0 for x in o) and o == sorted(o) else 1)' "$TM" "$PAIR" "$F1" "$F2" "$F3" "$F4" "$F5" \
    && ok "(2b) the order: the offset, the span select, den_window and the latch, the pair loop, step 4, the pair bit, the next span, the period loop, its select" \
    || bad "(2b) the select form's statements are out of order"
RR=$(body "$M" den_replay_range); AE=$(body "$M" den_apply_entry)
n1=$(grep -oF 'unsigned ws_until = 0u, ws_pair = 0u;' <<<"$RR" | wc -l); n2=$(grep -oF 'den_apply_entry(X, rec, &rec->e[i], &ws_until);' <<<"$RR" | wc -l)
n3=$(grep -oF 'den_tick(X, h, vpos, &ws_until, &ws_pair);' <<<"$RR" | wc -l); n4=$(grep -oF '*ws_until = 0u;' <<<"$AE" | wc -l); n5=$(grep -oF 'if (X->den_pgate == 0u) *ws_until = 0u;' <<<"$AE" | wc -l)
[ "$n1" = 1 ] && [ "$n2" = 3 ] && [ "$n3" = 1 ] && [ "$n4" = 6 ] && [ "$n5" = 2 ] \
    && ok "(2b) the span's plumbing: born once per range, handed to the range's three den_apply_entry calls and to den_tick; ended six times in den_apply_entry, the two loads under the closed gate" \
    || bad "(2b) the span's plumbing: born $n1, apply calls $n2, tick calls $n3, ends $n4, gated loads $n5 (want 1, 3, 1, 6, 2)"
n=$(grep -oE '\b(win_pair|koff|ws_until|ws_pair|den_wspan_t|step4_ev|clock_win)\b' <<<"$(strip "$R")" | wc -l)
[ "$n" = 0 ] && ok "(2b) the Reference keeps the per-period form (no win_pair, koff, ws_until, ws_pair, den_wspan_t)" || bad "(2b) the Reference holds the select form's names ($n)"
SEL=$(python3 -I -c '
import sys
t = sys.argv[1]; a = t.find("koff = ("); b = t.find("for (q = 0u; q < 4u; q++) {", a)
print(t[a:b] if a >= 0 and b > a else "")' "$TM")
for frag in 'c = (hpos == 0u) ? (uint16_t)(454u + ((q >= 2u) ? 1u : 0u)) : p;' \
            'if (p == AM_DEN_PICTURE_END_P && (q & 1u) == 0u) { X->den_pgate = 0u; }' \
            'if (c == hstart) { X->den_hdiw = 1u; X->den_pgate = 1u; }' \
            'if (c == hstop) { X->den_hdiw = 0u; }' \
            'vert = (p < AM_DEN_PICTURE_END_P) ? (int)X->den_vprev : vertical_open;' \
            'in_window = (vert && X->den_hdiw != 0u && X->den_pgate != 0u);'; do
    n=$(grep -oF "$frag" <<<"$SM" | wc -l)
    [ "$n" = 1 ] && ok "(2) step 4 holds: $frag" || bad "(2) step 4 lacks (or repeats) $frag ($n)"
done
python3 -I -c '
import sys
s = sys.argv[1]
o = [s.find(x) for x in ("c = (hpos", "if (p == AM_DEN_PICTURE_END_P", "if (c == hstart)", "if (c == hstop)", "vert = ", "in_window = ")]
sys.exit(0 if all(x >= 0 for x in o) and o == sorted(o) else 1)' "$SM" && ok "(2) step 4's order: the counter, the clear, HSTART, HSTOP, the vertical select, the decision" || bad "(2) step 4's statements are out of order"
# (3)
a=$(body "$M" den_window); b=$(body "$R" den_window)
[ -n "$a" ] && [ "$a" = "$b" ] && ok "(3) den_window: the same text (the vertical call's name declared)" || bad "(3) den_window differs between the trees"
# (4)
for t in machine reference; do
    f=$M; [ $t = reference ] && f=$R
    C=$(strip "$f" | tr -s ' \t\n' ' ')
    n=$(grep -oE '(den|chipset)->spr_armed\[n\] != 0u && c == hstart\)' <<<"$C" | wc -l)
    k=$(grep -oE 'den_sprites\((den|chipset), q, c, in_window,' <<<"$C" | wc -l)
    o=$(grep -oE 'p == hstart_n|== hstart_n|spr_armed\[n\] != 0u && p ==' <<<"$C" | wc -l)
    [ "$n" = 1 ] && [ "$k" = 1 ] && [ "$o" = 0 ] && ok "(4) $t: the sprite match reads c (once), den_sprites is called with c (once), no match on p" \
        || bad "(4) $t: sprite match on c $n, calls with c $k, matches on p $o (want 1, 1, 0)"
done
# (5)
a=$(body "$M" den_qr_seg); b=$(body "$R" den_qr_seg)
[ -n "$a" ] && [ "$a" = "$b" ] && ok "(5) den_qr_seg: the same text" || bad "(5) den_qr_seg differs between the trees or is absent"
QM=$(body "$M" den_quiet_run); QR=$(body "$R" den_quiet_run)
[ -n "$QM" ] && [ "$QM" = "$QR" ] && ok "(5) den_quiet_run: the same text (COLOR00's name declared)" || { bad "(5) den_quiet_run differs between the trees or is absent"; diff <(tr ';' '\n' <<<"$QM") <(tr ';' '\n' <<<"$QR") | head -6 | sed 's/^/      /'; }
# (6)
for t in machine reference; do
    f=$M; [ $t = reference ] && f=$R
    for fn in den_quiet_run den_qr_seg; do
        n=$(body "$f" $fn | grep -oE '\b(for|while|do)\b' | wc -l)
        [ "$n" = 0 ] && ok "(6) $t: $fn has no loop (O(1) in cnt; den_emit_run's loop is a call)" || bad "(6) $t: $fn has $n loop keywords"
    done
done
# (7)
for t in machine reference; do
    f=$M; fn=am_denise_reset; [ $t = reference ] && { f=$R; fn=am_chipset_reset; }
    B=$(body "$f" $fn)
    good=1
    for x in den_hdiw den_vlast den_vprev den_pgate; do
        n=$(grep -oF "X->$x = 0u;" <<<"$B" | wc -l); [ "$n" = 1 ] || good=0
    done
    [ $good = 1 ] && ok "(7) $t: $fn zeroes the four bytes, each once" || bad "(7) $t: $fn does not zero each of the four bytes exactly once"
done
# (8)
for t in machine reference; do
    f=$M; [ $t = reference ] && f=$R
    n=$(body "$f" den_load_words | grep -oF 'X->den_pgate = 1u;' | wc -l)
    [ "$n" = 1 ] && ok "(8) $t: den_load_words sets the gate once" || bad "(8) $t: den_load_words sets the gate $n times (want 1)"
done
# (9) T-SPELL
nm=$(grep -c '^#define AM_DEN_PICTURE_END_P ' "$ROOT/include/aminds/am_denise.h"); nr=$(grep -c '^#define AM_DEN_PICTURE_END_P ' "$ROOT/reference/include/aminds/am_chipset.h")
na=$(grep -rlE '#\s*define\s+AM_DEN_PICTURE_END_P\b' "$ROOT/src" "$ROOT/include" "$ROOT/reference/src" "$ROOT/reference/include" | wc -l)
[ "$nm" = 1 ] && [ "$nr" = 1 ] && [ "$na" = 2 ] && ok "(9) T-SPELL: AM_DEN_PICTURE_END_P defined once per tree, in the two headers, nowhere else" \
    || { echo "  [FAIL] *** T-SPELL the constant's definitions: machine header $nm, Reference header $nr, files $na (want 1, 1, 2)"; fail=1; }
RX='\b(p|c|a|b|lo|hi|e1|e2|cur|hstart|hstop)\s*(==|!=|<=|>=|<|>)\s*\(?\s*(\(unsigned\)\s*)?[0-9]+u?\b|\b[0-9]+u?\s*(==|!=|<=|>=|<|>)\s*(\(unsigned\)\s*)?\b(p|c|a|b|lo|hi|e1|e2|cur|hstart|hstop)\b'
echo "  (9) the literal regex: $RX"
for t in machine reference; do
    S="$SM $SEL"; Q=$QM; G=$(body "$M" den_qr_seg); [ $t = reference ] && { S=$SR; Q=$QR; G=$(body "$R" den_qr_seg); }   # REVISION 5.3: the machine's select form scanned too
    hits=$(printf '%s\n%s\n%s\n' "$S" "$Q" "$G" | grep -oE "$RX" | wc -l)
    [ "$hits" = 0 ] && ok "(9) T-SPELL $t: no bare literal compared with a position in step 4, den_qr_seg or den_quiet_run" \
        || { echo "  [FAIL] *** T-SPELL $t: $hits literal comparisons: $(printf '%s\n%s\n%s\n' "$S" "$Q" "$G" | grep -oE "$RX" | head -3 | tr '\n' ' ')"; fail=1; }
done
# (10)
if bash "$ROOT/tests/check_display_window_spelling.sh" >/dev/null 2>&1; then ok "(10) tests/check_display_window_spelling.sh passes, unchanged"; else bad "(10) tests/check_display_window_spelling.sh fails"; fi
if [ $fail = 0 ]; then echo "R0580 T-TEXT: PASS"; else echo "R0580 T-TEXT: FAIL"; fi
exit $fail
