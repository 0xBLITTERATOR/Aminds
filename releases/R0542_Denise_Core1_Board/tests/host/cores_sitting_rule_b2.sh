#!/usr/bin/env bash
#
# cores_sitting_rule_b2.sh - R0542 (ADR-0081 D14, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# ADR-0079 D11's common rule "re-run by a second reader"; specs/denise_core1_board.md 4.5): THE SECOND READER OF SITTING (b). A different
# implementation of the same rule as cores_sitting_rule.py b - shell and awk, sharing no code with it but the grammar checker it calls - run
# by the run sheet beside the first and required to give the same verdict. The rule (ADR-0080 D14, A-Q3 (c)): on each of the four boots the
# banner is a cores hash image (H H W W, W by cores-fw=on), tests/check_cores_log_grammar.sh passes, board_compare.sh's output (followed by
# its `EXIT <status>` line) holds `PASS over n fields` with n >= 3000, `BF: k lines equal, u not compared` and EXIT 0, and the capture holds
# no FATAL, no [FAIL] and no WARNING line; boots 1-2's [BH] lines are identical over the common prefix and boots 3-4's identical to theirs;
# on the last cores: status line of each W boot fqw > 0 and wws > 0, or the pair is INVALID. A board_compare.sh EXIT 3 (DAMAGED) makes that
# boot DAMAGED (its grammar failure, if any, read as the damage). FAIL outranks DAMAGED, which outranks INVALID.
# Francesco's reading, 2026-10-12 ("R0542 riga tagliata: a."): a capture's last line, if the file does not end with a newline, is the cut of
# the power-off: it is set aside before every read below, and board_compare.sh's output must then carry its `cut tail (power-off), not
# compared` note, else the boot is a FAIL. Only the final line, and only if unterminated; nothing else changes.
# Usage: bash cores_sitting_rule_b2.sh <cap1> <cap2> <cap3> <cap4> <cmp1> <cmp2> <cmp3> <cmp4>     exit 0 PASS, 1 FAIL, 3 DAMAGED, 4 INVALID
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
[ $# -eq 8 ] || { echo "usage: $0 <cap1..cap4> <cmp1..cmp4>"; exit 2; }
CAPS=("$1" "$2" "$3" "$4"); CMPS=("$5" "$6" "$7" "$8")
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_b2.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
FAIL=0; DMG=0; INV=0
ROLE=(H H W W)
for i in 0 1 2 3; do
    c="${CAPS[$i]}"; k="${CMPS[$i]}"
    tr -d '\r\000' < "${c}" > "${X}/c${i}"
    tail_cut=0
    if [ -s "${X}/c${i}" ] && [ "$(tail -c 1 "${X}/c${i}" | od -An -tx1 | tr -d ' \n')" != 0a ]; then   # CT-UNTERMINATED: only without a final newline
        tail_cut=1
        head -n -1 "${X}/c${i}" > "${X}/c${i}.body"; mv "${X}/c${i}.body" "${X}/c${i}"                      # CT-LASTONLY: only the final line
    fi
    grep '^\[BH\] ' "${X}/c${i}" > "${X}/bh${i}" || true
    bash "${ROOT}/tests/check_cores_log_grammar.sh" "${c}" > /dev/null 2>&1; g=$?
    # one awk pass over the capture and the comparison output: the boot's own verdict
    res=$(awk -v role="${ROLE[$i]}" -v gram="${g}" -v tailcut="${tail_cut}" '
        FNR == 1 { file++ }
        file == 1 && /^=== Aminds IMAGE: / && !ban { ban = 1; cfg = $0; sub(/^[^[]*\[/, "", cfg); sub(/\].*$/, "", cfg) }
        file == 1 && (/FATAL/ || /\[FAIL\]/ || /WARNING/) { stop = 1 }
        file == 1 && (/^\[R0449 KS\] t=/ && / cores: kind=/ || /^ cores: kind=/) {
            for (j = 1; j <= NF; j++) { split($j, kv, "="); if (kv[1] == "fqw") fqw = kv[2]; if (kv[1] == "wws") wws = kv[2] }
        }
        file == 2 && /^PASS over [0-9]+ fields/ { n = $3 }
        file == 2 && /^BF: [0-9]+ lines equal, [0-9]+ not compared$/ { bf = 1 }
        file == 2 && /^cut tail \(power-off\), not compared: / { note = 1 }
        file == 2 && /^EXIT [0-9]+/ { ex = $2 }
        END {
            ncfg = split(cfg, t, " "); sc = 0; bh = 0; fw = 0
            for (j = 1; j <= ncfg; j++) { if (t[j] == "smp-cores=on") sc = 1; if (t[j] == "board-hash=on") bh = 1; if (t[j] == "cores-fw=on") fw = 1 }
            r = (fw ? "W" : "H"); dmg = (ex == "3")
            bad = (!sc || !bh || r != role || stop || (ex != "0" && ex != "3") || n == "" || n + 0 < 3000 || (!dmg && (!bf || gram != 0 || (tailcut && !note))))
            printf "%s %s %d %d\n", (bad ? "FAIL" : (dmg ? "DAMAGED" : "ok")), (n == "" ? "-" : n), fqw + 0, wws + 0
        }' "${X}/c${i}" "${k}")
    set -- ${res}
    echo "boot $((i + 1)) (${ROLE[$i]}): $1; n $2; fqw $3 wws $4"
    case "$1" in FAIL) FAIL=1;; DAMAGED) DMG=1;; esac
    if [ "${ROLE[$i]}" = W ] && { [ "$3" -eq 0 ] || [ "$4" -eq 0 ]; }; then INV=1; fi
done
# the [BH] streams over their common prefixes
prefix_eq() { awk 'NR == FNR { a[FNR] = $0; na = FNR; next } { if (FNR <= na && a[FNR] != $0) { d = 1; exit } } END { exit d }' "$1" "$2"; }
if prefix_eq "${X}/bh0" "${X}/bh1"; then echo "pair 1-2: [BH] identical over the common prefix"; else echo "pair 1-2: [BH] DIFFER"; FAIL=1; fi
REF="${X}/bh0"; [ "$(wc -l < "${X}/bh1")" -gt "$(wc -l < "${X}/bh0")" ] && REF="${X}/bh1"
if prefix_eq "${REF}" "${X}/bh2" && prefix_eq "${REF}" "${X}/bh3"; then echo "pair 3-4: [BH] identical to boots 1-2's"; else echo "pair 3-4: [BH] DIFFER"; FAIL=1; fi
if [ "${FAIL}" -eq 1 ]; then V=FAIL; E=1; elif [ "${DMG}" -eq 1 ]; then V=DAMAGED; E=3; elif [ "${INV}" -eq 1 ]; then V=INVALID; E=4; else V=PASS; E=0; fi
echo "SITTING (b): ${V}"
exit "${E}"
