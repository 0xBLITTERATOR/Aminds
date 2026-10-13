#!/usr/bin/env bash
#
# cores_sitting_rule_c2.sh - R0542 Part B (ADR-0081 D14, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
# A-Q3 c."; ADR-0079 D11's common rule "re-run by a second reader"; specs/denise_core1_board.md 6.7): THE SECOND READER OF SITTING (c). A
# different implementation of the same rule as cores_sitting_rule.py c - shell and awk, sharing no code with it but the grammar checker it
# calls - run by the run sheet beside the first and required to give the same verdict.
# The rule (ADR-0080 D14): boots 1-2 are Capricorn One to t=205, boot 3 State of the Art to t=180, each a K image (smp-cores=on,
# cores-k=on, its title in the banner's disk=). A FATAL, [FAIL] or WARNING line in any boot is a STOP. Otherwise a boot is DAMAGED if the
# grammar checker fails it, if it is not the K image of its title, if its last status line is before its stop time, if a [CK]/[CH] line
# fails its check, or (boots 1-2) if a window t = 185, 190, 195, 200 lacks its status line or one of its three [CK] lines; a damaged
# boot's windows are not read. Each window of an intact Capricorn One boot is VALID iff late == fields (the status line's aw: fields= and
# late=), throttled=0x00000000, n of P and of S >= 80, and |rho_P / rho_S - 1| <= 1e-3 (rho = cyc / ticks of the class's line); the
# milestone returns iff a window is invalid or its T_P = cyc_P / lines_P is above 96,450. Verdict: STOP, else MILESTONE RETURNS TO
# FRANCESCO, else DAMAGED, else PASS; exit 5, 1, 3, 0. Francesco's cut-tail reading: a capture's last line, if unterminated, is set aside.
# Integer comparisons where the products stay exact in awk's doubles (cyc_P <= 96450 * lines_P); the cross-check in doubles, far from its
# boundary in every case the selftest builds (a reading on the boundary itself would be read by the first reader's exact rationals).
# Usage: bash cores_sitting_rule_c2.sh <capricorn-boot-1> <capricorn-boot-2> <state-of-the-art-boot>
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
[ $# -eq 3 ] || { echo "usage: $0 <capricorn1> <capricorn2> <sota>"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_c2.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
STOP=0; RET=0; DMG=0
TITLE=("Capricorn One" "Capricorn One" "State of the Art"); STOPT=(205 205 180)
i=0
for c in "$@"; do
    tr -d '\r\000' < "${c}" > "${X}/c"
    PN=$(picocom_strip "${X}/c"); [ -z "${PN}" ] || printf '%s\n' "${PN}" | sed "s/^/boot $((i + 1)): /"   # D1: picocom's own text first
    if [ -s "${X}/c" ] && [ "$(tail -c 1 "${X}/c" | od -An -tx1 | tr -d ' \n')" != 0a ]; then   # CT-UNTERMINATED: only without a final newline
        head -n -1 "${X}/c" > "${X}/c.body"; mv "${X}/c.body" "${X}/c"                          # CT-LASTONLY: only the final line
    fi
    bash "${ROOT}/tests/check_cores_log_grammar.sh" "${c}" > /dev/null 2>&1; g=$?
    res=$(LC_ALL=C awk -v title="${TITLE[$i]}" -v stopt="${STOPT[$i]}" -v judged=$([ "$i" -lt 2 ] && echo 1 || echo 0) -v gram="${g}" '
        function fnv(s,    h, i, c, lo, hi, nlo, nhi) {   # FNV-1a 64 in two 32-bit halves (awk doubles hold 53 bits)
            lo = 2216829733; hi = 3421674724              # 0xcbf29ce4:84222325
            for (i = 1; i <= length(s); i++) {
                c = ord[substr(s, i, 1)]
                lo = bxor(lo, c)
                # (hi:lo) * 0x100000001b3 mod 2^64 = (hi:lo) * 0x1b3 + (lo << 40): the low 24 bits of lo, shifted 8, land in hi
                nlo = lo * 435; nhi = hi * 435 + int(nlo / 4294967296) + (lo % 16777216) * 256
                lo = nlo % 4294967296; hi = nhi % 4294967296
            }
            return sprintf("%08x%08x", hi, lo)
        }
        function bxor(a, b,    r, p) { r = 0; p = 1; while (a > 0 || b > 0) { if ((a % 2) != (b % 2)) r += p; a = int(a / 2); b = int(b / 2); p *= 2 } return r }
        BEGIN { for (k = 0; k < 256; k++) ord[sprintf("%c", k)] = k }
        /^=== Aminds IMAGE: / && !ban { ban = 1; cfg = $0; sub(/^[^[]*\[/, "", cfg); sub(/\].*$/, "", cfg) }
        /FATAL/ || /\[FAIL\]/ || /WARNING/ { stop = 1 }
        /^\[R0449 KS\] t=[0-9]+s / { tt = substr($3, 3) + 0; if (!(tt in st)) st[tt] = $0; if (tt > last) last = tt; nst++ }
        /^\[CK\] / || /^\[CH\] / {
            pre = $0; sub(/ [0-9a-f]+$/, "", pre)
            if (fnv(pre) != $NF) { badck = 1; next }
            if ($1 == "[CK]") { key = $2 " " $3; if (!(key in ck)) ck[key] = $0 }
        }
        function field(line, name,    a, n, j, kv) { n = split(line, a, " "); for (j = 1; j <= n; j++) { if (index(a[j], name "=") == 1) return substr(a[j], length(name) + 2) } return "" }
        function awf(line, name,    p, s) { p = index(line, " aw: "); s = substr(line, p); return field(s, name) }
        END {
            if (stop) { print "STOP"; exit }
            dmg = (gram != 0) || badck || (last < stopt) || index(cfg, "smp-cores=on") == 0 || index(cfg, "cores-k=on") == 0 || index(cfg, "disk=" title) == 0
            ret = 0
            if (judged) {
                split("185 190 195 200", W, " ")
                for (j = 1; j <= 4; j++) {
                    w = W[j]
                    if (!(w in st) || !((w " P") in ck) || !((w " S") in ck) || !((w " 1") in ck)) { dmg = 1; continue }
                    s = st[w]; P = ck[w " P"]; S = ck[w " S"]
                    fl = awf(s, "fields"); la = awf(s, "late"); th = field(s, "throttled")
                    nP = field(P, "n") + 0; nS = field(S, "n") + 0
                    cP = field(P, "cyc") + 0; lP = field(P, "lines") + 0; kP = field(P, "ticks") + 0
                    cS = field(S, "cyc") + 0; kS = field(S, "ticks") + 0
                    valid = (fl != "" && la == fl && th == "0x00000000" && nP >= 80 && nS >= 80 && kP > 0 && cS > 0 && kS > 0 && cP > 0 && lP > 0)
                    if (valid) { x = (cP / kP) / (cS / kS) - 1; if (x < 0) x = -x; if (x > 0.001) valid = 0 }
                    if (!valid || cP > 96450 * lP) ret = 1
                }
            }
            if (dmg) { print "DAMAGED " ret; exit }
            print "OK " ret
        }' "${X}/c")
    case "${res}" in
        STOP*) STOP=1; echo "boot $((i + 1)): STOP";;
        DAMAGED*) DMG=1; echo "boot $((i + 1)): DAMAGED (windows not read)";;
        "OK 1") RET=1; echo "boot $((i + 1)): intact; a window invalid or above 96,450";;
        *) echo "boot $((i + 1)): intact; its windows valid and at or below 96,450";;
    esac
    i=$((i + 1))
done
if [ "${STOP}" -eq 1 ]; then V=STOP; E=5; elif [ "${RET}" -eq 1 ]; then V="MILESTONE RETURNS TO FRANCESCO"; E=1; elif [ "${DMG}" -eq 1 ]; then V=DAMAGED; E=3; else V=PASS; E=0; fi
echo "SITTING (c): ${V}"
exit "${E}"
