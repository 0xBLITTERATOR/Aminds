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
# R0542 A1 (ADR-0081 Amendment A1 D21.2, RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."): a W
# boot's banner must also hold cores-depth=32; a W capture without it is an old W image (the retired forced-wait image) and the boot is a FAIL.
# Usage: bash cores_sitting_rule_b2.sh <cap1> <cap2> <cap3> <cap4> <cmp1> <cmp2> <cmp3> <cmp4>     exit 0 PASS, 1 FAIL, 3 DAMAGED, 4 INVALID
set -u
# picocom_strip FILE (Francesco's decision D1, 2026-10-12, "R0542 seduta b: D1 a"; FILE has had its CR and NUL dropped): picocom's OWN text is not board
# output. Its header (26 lines, "picocom v3.1" through "Terminal ready", the port line's device the only variable word) at the very start and its
# closing block (the newline picocom prints before it, then "Terminating...", "Skipping tty reset...", "Thanks for using picocom", each ending with a
# newline) at the very end are removed, matched by exact text and only there; the same words anywhere else are board lines. A note per removed block is
# printed. The cut-tail rule then applies unchanged to what is left. The marked lines PC-* are the conditions mutate_cut_tail.sh drops in a scratch copy.
pc_header() { printf '%s\n' "picocom v3.1" "" "port is        : $1" "flowcontrol    : none" "baudrate is    : 115200" "parity is      : none" "databits are   : 8" \
    "stopbits are   : 1" "escape is      : C-a" "local echo is  : no" "noinit is      : no" "noreset is     : no" "hangup is      : no" \
    "nolock is      : no" "send_cmd is    : sz -vv" "receive_cmd is : rz -vv -E" "imap is        : " "omap is        : " \
    "emap is        : crcrlf,delbs," "logfile is     : none" "initstring     : none" "exit_after is  : not set" "exit is        : no" "" \
    "Type [C-a] [C-h] to see available commands" "Terminal ready"; }
picocom_strip() {
    local f="$1" s pl port e nl
    s=1                                                                                  # PC-START: the header is the capture's first 26 lines
    pl=$(sed -n "$((s + 2))p" "${f}")
    if printf '%s\n' "${pl}" | grep -qE '^port is        : /dev/[A-Za-z0-9_./-]+$'; then
        port="${pl#port is        : }"
        if [ "$(awk 'END { print NR }' "${f}")" -gt $((s + 25)) ] && tail -n +"${s}" "${f}" | head -n 26 | cmp -s - <(pc_header "${port}"); then   # PC-EXACT-H: all 26 lines, byte for byte
            { head -n $((s - 1)) "${f}"; tail -n +$((s + 26)) "${f}"; } > "${f}.pc"; mv "${f}.pc" "${f}"
            echo "picocom header removed (not board output): 26 lines"
        fi
    fi
    nl=$(awk 'END { print NR }' "${f}")
    e=$((nl - 2))                                                                        # PC-END: the three closing lines are the file's last three
    if [ "${e}" -gt 1 ] && [ "$(tail -c 1 "${f}" | od -An -tx1 | tr -d ' \n')" = 0a ] \
       && [ "$(sed -n "${e},$((e + 2))p" "${f}")" = "$(printf '%s\n%s\n%s' "Terminating..." "Skipping tty reset..." "Thanks for using picocom")" ]; then   # PC-EXACT-T: all three, exactly
        { head -n $((e - 1)) "${f}" | head -c -1; tail -n +$((e + 3)) "${f}"; } > "${f}.pc"; mv "${f}.pc" "${f}"   # the newline before them is picocom's too
        echo "picocom trailer removed (not board output): 3 lines"
    fi
}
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
    PN=$(picocom_strip "${X}/c${i}"); [ -z "${PN}" ] || printf '%s\n' "${PN}" | sed "s/^/boot $((i + 1)): /"   # D1: picocom's own text first
    pn_want=$(printf '%s' "${PN}" | grep -c . || true)
    tail_cut=0
    if [ -s "${X}/c${i}" ] && [ "$(tail -c 1 "${X}/c${i}" | od -An -tx1 | tr -d ' \n')" != 0a ]; then   # CT-UNTERMINATED: only without a final newline
        tail_cut=1
        head -n -1 "${X}/c${i}" > "${X}/c${i}.body"; mv "${X}/c${i}.body" "${X}/c${i}"                      # CT-LASTONLY: only the final line
    fi
    grep '^\[BH\] ' "${X}/c${i}" > "${X}/bh${i}" || true
    bash "${ROOT}/tests/check_cores_log_grammar.sh" "${c}" > /dev/null 2>&1; g=$?
    # one awk pass over the capture and the comparison output: the boot's own verdict
    res=$(awk -v role="${ROLE[$i]}" -v gram="${g}" -v tailcut="${tail_cut}" -v pnwant="${pn_want}" '
        FNR == 1 { file++ }
        file == 1 && /^=== Aminds IMAGE: / && !ban { ban = 1; cfg = $0; sub(/^[^[]*\[/, "", cfg); sub(/\].*$/, "", cfg) }
        file == 1 && (/FATAL/ || /\[FAIL\]/ || /WARNING/) { stop = 1 }
        file == 1 && (/^\[R0449 KS\] t=/ && / cores: kind=/ || /^ cores: kind=/) {
            for (j = 1; j <= NF; j++) { split($j, kv, "="); if (kv[1] == "fqw") fqw = kv[2]; if (kv[1] == "wws") wws = kv[2] }
        }
        file == 2 && /^PASS over [0-9]+ fields/ { n = $3 }
        file == 2 && /^BF: [0-9]+ lines equal, [0-9]+ not compared$/ { bf = 1 }
        file == 2 && /^cut tail \(power-off\), not compared: / { note = 1 }
        file == 2 && /^picocom (header|trailer) removed \(not board output\)/ { pnhave++ }
        file == 2 && /^EXIT [0-9]+/ { ex = $2 }
        END {
            ncfg = split(cfg, t, " "); sc = 0; bh = 0; fw = 0; d32 = 0
            for (j = 1; j <= ncfg; j++) { if (t[j] == "smp-cores=on") sc = 1; if (t[j] == "board-hash=on") bh = 1; if (t[j] == "cores-fw=on") fw = 1; if (t[j] == "cores-depth=32") d32 = 1 }
            r = (fw ? "W" : "H"); dmg = (ex == "3"); oldw = (r == "W" && !d32)
            bad = (!sc || !bh || r != role || oldw || stop || (ex != "0" && ex != "3") || n == "" || n + 0 < 3000 || (!dmg && (!bf || gram != 0 || (tailcut && !note) || pnwant != pnhave + 0)))
            printf "%s %s %d %d %d\n", (bad ? "FAIL" : (dmg ? "DAMAGED" : "ok")), (n == "" ? "-" : n), fqw + 0, wws + 0, oldw
        }' "${X}/c${i}" "${k}")
    set -- ${res}
    echo "boot $((i + 1)) (${ROLE[$i]}): $1; n $2; fqw $3 wws $4$([ "$5" = 1 ] && echo '; an old W image (no cores-depth=32 in its banner)')"
    nv="$2"; [ "${nv}" != "-" ] || nv=0
    head -n "${nv}" "${X}/bh${i}" > "${X}/bhv${i}"; mv "${X}/bhv${i}" "${X}/bh${i}"   # the [BH] lines over this boot's valid prefix (board_compare.sh's n)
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
