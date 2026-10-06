#!/usr/bin/env bash
# R0530 (ADR-0023 Amendment A1, spec section 3.6): the level-latch rule is the SAME TEXT in both trees, and nothing decides on irq_prev_* any more.
#   check_level_latch_text.sh [tree-root]      (default: the repository; a scratch copy for the mutants)
# Checks, per tree (src/machine/am_chipset.c and reference/src/machine/am_chipset.c):
#   - the PORTS/EXTER block of am_chipset_tick (its comment and its code) is byte-identical between the two trees;
#   - its two conditions read the INTREQ bit (PORTS, EXTER) and no condition anywhere reads irq_prev_a / irq_prev_b;
#   - it still assigns irq_prev_a / irq_prev_b once each per colour clock, and its comment names I-5, R-0023-I5, A1.D2, R-0023-TIMING;
#   - the INTREQ-write statements sit immediately before the tail's derive_ipl, are guarded by reg == AM_CHIPSET_CUSTOM_INTREQ, read
#     cia_a.irq_line and cia_b.irq_line, are the same text in both trees, and their comment names the SECOND READ of those lines,
#     A1.D2, R-0023-TIMING and I-5 (Manifest 16.3: a coupling is named, not discovered);
#   - the field comment of include/aminds/am_chipset.h (irq_prev_*) is byte-identical between the trees and says no decision reads them.
set -u
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)}"
cd "$ROOT" || exit 2
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }

NEW=src/machine/am_chipset.c
REF=reference/src/machine/am_chipset.c
NEWH=include/aminds/am_chipset.h
REFH=reference/include/aminds/am_chipset.h
for f in "$NEW" "$REF" "$NEWH" "$REFH"; do [ -f "$f" ] || { echo "check_level_latch_text: missing $f"; exit 2; }; done

# the tick block: from the comment's opening line to the closing brace after the irq_prev_b assignment
block() {
    awk '
        /as amended by R0530 \(Amendment A1,$/ && !found { found = 1; start = NR - 1 }
        { line[NR] = $0 }
        END {
            if (!found) exit 1
            for (i = start; i <= NR; i++) {
                print line[i]
                if (line[i] ~ /chipset->irq_prev_b = chipset->cia_b\.irq_line;/) { print line[i + 1]; exit 0 }
            }
            exit 1
        }' "$1"
}
# the write-path statements: from the comment opening before "interpretation I-5, A1.D2)" to the closing brace of the if, plus the derive_ipl after it
wblock() {
    awk '
        /R0530 \(ADR-0023 Amendment A1, interpretation I-5, A1\.D2\)/ && !found { found = 1; start = NR - 1 }
        { line[NR] = $0 }
        END {
            if (!found) exit 1
            for (i = start; i <= NR; i++) {
                print line[i]
                if (line[i] ~ /^    derive_ipl\(chipset\);$/) exit 0
            }
            exit 1
        }' "$1"
}
fblock() {
    awk '
        /R0407 \(ADR-0023 Decision 5\) as amended by R0530 \(Amendment A1,$/ && !found { found = 1; start = NR - 1 }
        { line[NR] = $0 }
        END {
            if (!found) exit 1
            for (i = start; i <= NR; i++) {
                print line[i]
                if (line[i] ~ /uint8_t irq_prev_b;/) exit 0
            }
            exit 1
        }' "$1"
}

TB="$(block "$NEW")"; TR="$(block "$REF")"
[ -n "$TB" ] && [ -n "$TR" ] && ok "both trees carry the amended PORTS/EXTER block" || bad "the amended PORTS/EXTER block is missing from a tree"
[ "$TB" = "$TR" ] && ok "the PORTS/EXTER block (comment and code) is byte-identical between src/ and reference/" || bad "the PORTS/EXTER block differs between src/ and reference/"

for pair in "src:$NEW:$TB" "reference:$REF:$TR"; do
    name="${pair%%:*}"; rest="${pair#*:}"; file="${rest%%:*}"; blk="${rest#*:}"
    echo "$blk" | grep -q 'if (chipset->cia_a.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u) {' \
        && ok "$name: the PORTS condition reads the INTREQ bit" || bad "$name: the PORTS condition does not read the INTREQ bit"
    echo "$blk" | grep -q 'if (chipset->cia_b.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u) {' \
        && ok "$name: the EXTER condition reads the INTREQ bit" || bad "$name: the EXTER condition does not read the INTREQ bit"
    if grep -nE 'irq_prev_[ab] *(==|!=)|irq_prev_[ab] *\) *(==|!=)' "$file" >/dev/null; then
        bad "$name: a condition reads irq_prev_a / irq_prev_b ($(grep -nE 'irq_prev_[ab] *(==|!=)' "$file" | head -1))"
    else
        ok "$name: no condition reads irq_prev_a / irq_prev_b"
    fi
    [ "$(echo "$blk" | grep -c 'chipset->irq_prev_a = chipset->cia_a.irq_line;')" = 1 ] \
        && [ "$(echo "$blk" | grep -c 'chipset->irq_prev_b = chipset->cia_b.irq_line;')" = 1 ] \
        && ok "$name: irq_prev_a and irq_prev_b are each assigned once per colour clock in the block" \
        || bad "$name: irq_prev_* are not each assigned exactly once in the block"
    miss=""
    for w in 'I-5' 'R-0023-I5' 'A1.D2' 'R-0023-TIMING'; do echo "$blk" | grep -qF -- "$w" || miss="$miss $w"; done
    [ -z "$miss" ] && ok "$name: the block comment names I-5, R-0023-I5, A1.D2 and R-0023-TIMING" || bad "$name: the block comment does not name:$miss"
done

WB="$(wblock "$NEW")"; WR="$(wblock "$REF")"
[ -n "$WB" ] && [ -n "$WR" ] && ok "both trees carry the INTREQ-write statements" || bad "the INTREQ-write statements are missing from a tree"
[ "$WB" = "$WR" ] && ok "the INTREQ-write statements (comment and code) are byte-identical between src/ and reference/" || bad "the INTREQ-write statements differ between src/ and reference/"
for pair in "src:$WB" "reference:$WR"; do
    name="${pair%%:*}"; blk="${pair#*:}"
    echo "$blk" | grep -qF 'if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) {' && ok "$name: the statements are guarded by reg == AM_CHIPSET_CUSTOM_INTREQ" || bad "$name: not guarded by reg == AM_CHIPSET_CUSTOM_INTREQ"
    echo "$blk" | grep -qF 'if (chipset->cia_a.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS); }' \
        && echo "$blk" | grep -qF 'if (chipset->cia_b.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER); }' \
        && ok "$name: they read cia_a.irq_line and cia_b.irq_line and set PORTS and EXTER" || bad "$name: the PORTS/EXTER re-set statements are not as specified"
    [ "$(echo "$blk" | tail -1)" = "    derive_ipl(chipset);" ] && ok "$name: they sit immediately before the tail's derive_ipl" || bad "$name: not immediately before derive_ipl"
    miss=""
    for w in 'SECOND READ' 'A1.D2' 'R-0023-TIMING' 'I-5'; do echo "$blk" | grep -qF -- "$w" || miss="$miss '$w'"; done
    [ -z "$miss" ] && ok "$name: their comment names the second read, A1.D2, R-0023-TIMING and I-5" || bad "$name: their comment does not name:$miss"
done
# the second read is the only one: exactly one such statement per tree
for pair in "src:$NEW" "reference:$REF"; do
    name="${pair%%:*}"; file="${pair#*:}"
    [ "$(grep -c 'if (chipset->cia_a.irq_line != 0u) { chipset->intreq = ' "$file")" = 1 ] \
        && ok "$name: exactly one write-path re-set of PORTS from the line" || bad "$name: not exactly one write-path re-set of PORTS from the line"
done

FB="$(fblock "$NEWH")"; FR="$(fblock "$REFH")"
[ -n "$FB" ] && [ -n "$FR" ] && ok "both headers carry the irq_prev_* field comment" || bad "the irq_prev_* field comment is missing from a header"
[ "$FB" = "$FR" ] && ok "the irq_prev_* field comment is byte-identical between include/ and reference/include/" || bad "the irq_prev_* field comment differs between the trees"
echo "$FB" | grep -qF 'NO DECISION READS IT' && ok "the field comment says no decision reads irq_prev_*" || bad "the field comment does not say no decision reads irq_prev_*"

if [ $fail = 0 ]; then echo "check_level_latch_text: PASS"; else echo "check_level_latch_text: FAIL"; fi
exit $fail
