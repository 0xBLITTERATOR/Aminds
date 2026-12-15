#!/usr/bin/env bash
#
# tools/board_compare.sh CAPTURE ROM ADF [DF1_ADF [DF2_ADF [DF3_ADF]]]
#
# R0571 (ADR-0092 D8.4; ADR-0070 Amendment A2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; spec 8.2-8.3) - ONLY for a
# capture holding an `[XD] drives.txt:` line (an image built with AMINDS_EXT_DRIVES), in either form (`external=<N> profile=<name>`, or
# `<reason> - profile a500_pal`, replayed with a500_pal, acceptable by R0570's DF0-profile equality, its spec 12.2-12.4): the exporter is
# REFEXPORT_XD (default build/refexport_xd), whose --version id must equal the banner's (the existing check, against it); the profile is the
# line's; the `[BM] df<K>` lines, in K order, each K within the profile, their count equal to the extra ADFs given, the i-th extra ADF's
# `oracle fnv` equal to the i-th line's medium_id; the replay passes --machine-profile and one --adf-df<K> per line. Any mismatch: REFUSED
# with its reason. A capture with no `[XD]` line takes today's path exactly, and extra ADF arguments are then REFUSED.
# R0522 (ADR-0070 D6, ratified 2026-10-04) - THE BOARD'S BARRIER HASH AGAINST
# THE HOST RUN OF THE SAME BUILD. CAPTURE is the UART capture of the
# `r0522-hash` image (AMINDS_BOARD_HASH=ON); ROM and ADF are the files the
# board ran, read in place (the ADF as it was at the power-on insert: compare
# `oracle fnv ADF` with the capture's [BM] line).
#
# THE PROCEDURE (ADR-0070 D6):
#   1. the banner's build identity (`board-hash=on id=...`) must equal
#      `refexport_new --version`, and must not be a dirty build; the ROM's
#      sha256 prefix in the Kickstart banner must be the ROM's; the [BM]
#      line's medium_id must be `oracle fnv ADF`. Otherwise REFUSED.
#   2. n is the length of the run of VALID [BH] lines from index 0: each with
#      a passing <check>, continuous indices, its <bi_count>, <bi_digest> and
#      <bk_count> equal to the [BI]/[BK] lines between it and the previous
#      [BH] (bytes from '[' up to, not including, the line end), <drops> 0,
#      no "unsupported" record, and no [BK] among the lines it vouches for. An
#      invalid line that ends the run is DAMAGE (never a divergence); a [BK]
#      ends it as a STOP (R-0070-KV). Fields 0..n-1 stay comparable.
#   3. the script is EXACTLY the [BI] lines preceding [BH] n-1, tag stripped -
#      each vouched by [BH] 0..n-1, all before any [BK]. Sufficient: an event
#      that can affect field n-1 is applied at a boundary at or before field
#      n-1's last barrier, its [BI] line is emitted before that boundary's
#      barriers call, and [BH] n-1 is appended after that call or a later one.
#   4. the new-machine exporter replays it until `oracle barriers
#      --fold-fields` shows at least n + 1 COMPLETE partitions (n + 2 fields
#      first, more if a reset merged partitions); its E lines must match the
#      script - as many, each at its key, no SKIPPED-late.
#   5. exactly the first n fields are compared by index (frame, first serial,
#      barriers, fold).
#
#   6. R0542 (ADR-0081 D8.5, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
#      A-Q3 c."; ADR-0080 D15.3 and ADR-0070 D4 as amended) - ONLY for a capture
#      whose banner holds ` smp-cores=on` (every earlier capture takes no new
#      step and prints exactly what it printed): the [BF] lines. A line is
#      VALID if it has five fields ([BF], n, a 16-hex hash, a decimal lines, a
#      16-hex check), its check is `oracle fnv` of its text before the last
#      space, and its n is the next ordinal from 0; the first invalid one ends
#      the run (DAMAGE), and zero valid [BF] lines is damage too. The valid
#      lines that precede, in capture order, the last valid [BH] line (the one
#      step 5 compares last) are compared by n with fields 3 (frame_hash) and 6
#      (frame_lines) of the host manifest's F line n; those after it are not
#      determined by the host script and are counted, not compared (read as
#      ADR-0080 D14's "every [BF] equals the host's frame hash": every [BF] the
#      host script determines, ADR-0081 D8.5, N1).
#
# OUTPUT, one verdict:
#   PASS over n fields[, comparison stopped at [BK] at field F]   exit 0
#   FAIL at field k: ...      (a blocking defect, ADR-0070 D6)     exit 1
#   REFUSED: ...              (build id, ROM, ADF, usage)          exit 2
# and, when damage ended the run of valid lines, a line
#   DAMAGED at field k: ...   before the verdict over 0..k-1;      exit 3
#                             (exit 1 if that comparison FAILs)
# R0542 (step 6, cores captures only): before the PASS line, one line
#   BF: <k> lines equal, <u> not compared
#   FAIL at [BF] n: board <hash> <lines>, host <hash> <lines>     exit 1
#   FAIL at [BF] k: the host run has only m F lines               exit 1
#   DAMAGED at [BF] n: ...    (after comparing the lines before it) exit 3
#
# R0542 (Francesco's ruling 2026-10-12, "R0542 riga tagliata: a."; ADR-0080 D14 / ADR-0081 D14 as he read them), cores captures only
# (a banner with ` smp-cores=on`): the capture's LAST line, if the file does not end with a newline, is the cut of the power-off. It is
# set aside before every step, and the output says so on a line
#   cut tail (power-off), not compared: <bytes> bytes, first characters '<...>'
# and the comparison runs on everything before it. Only the final line, and only when unterminated: a terminated damaged line, a damaged
# line anywhere else, a lost line and (dropped as above) a NUL stay exactly as they were. A capture without ` smp-cores=on` (R0522's,
# R0532's) is read exactly as before: this tool's behaviour for it is unchanged.
#
# R0542 (Francesco's decision D1, 2026-10-12, "R0542 seduta b: D1 a"), cores captures only: a picocom capture holds picocom's OWN text, which is not
# board output - its header (26 lines, "picocom v3.1" through "Terminal ready") at the very start and its closing block ("Terminating...", "Skipping
# tty reset...", "Thanks for using picocom", with the newline picocom prints before it) at the very end. Each is removed before the cut-tail rule, matched
# by exact text and only at the start and at the end, and the output says so on a line
#   picocom header removed (not board output): 26 lines            picocom trailer removed (not board output): 3 lines
# The same words anywhere else, or a line that is not exactly picocom's, stay board lines. A capture made with cat | tee has none of this text and
# is read as before. The cut-tail rule then applies unchanged to what is left (a board line that follows the cut is still DAMAGED).
#
# --selftest (R0542, SPEC 4.4): the [BF] step's cases on synthetic captures
# and a synthetic host manifest built in the script (no ROM, no exporter):
# the golden set passes with its <u>; a flipped hash digit FAILs with its n;
# a planted wrong colour word FAILs; a damaged byte, a lost line and a
# cores capture without [BF] lines are DAMAGED, never FAIL; an R0522
# capture (no smp-cores=on) takes no step. Exit 0 iff every case holds.
#
# Environment: REFEXPORT_NEW, REFEXPORT_XD (R0571: an XD capture's exporter), ORACLE (default build/refexport_new,
# build/oracle); AMINDS_BOARD_COMPARE_ALLOW_DIRTY=1 accepts a dirty build for
# R0522's host tests, which run on an uncommitted tree: the tool says so, and
# every PASS it then prints carries " - NOT ADMISSIBLE (dirty build)", so such
# a verdict can never stand as the sitting's (ADR-0070 D2: the sitting's tool
# refuses a dirty build; a sitting never sets it); TMPDIR for the scratch directory (removed on exit).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RX="${REFEXPORT_NEW:-${ROOT}/build/refexport_new}"
OR="${ORACLE:-${ROOT}/build/oracle}"

refuse() { echo "REFUSED: $*"; exit 2; }
NOTADM=""

# xd_step CAP ORACLE [ADF1 [ADF2 [ADF3]]] (R0571, spec 8.2): for a capture with an [XD] line, prints "XD <profile>" and then, one per
# line, the replay's extra arguments ("--adf-df<K>" and the ADF's path, so a path may hold blanks); for a capture without one, prints
# "NONE" when no extra ADF was given; any mismatch prints "REFUSED: <reason>". Status 0 when it printed XD or NONE, 2 when it refused.
# --selftest runs it on synthetic captures.
xd_step() {
    local cap="$1" ora="$2" xl prof n bm ks k id i af args=""; shift 2
    xl=$(grep -a -m1 '^\[XD\] drives\.txt: ' "${cap}" || true)
    if [ -z "${xl}" ]; then
        [ $# -eq 0 ] || { echo "REFUSED: ${#} extra ADF argument(s) with a capture that has no [XD] line"; return 2; }
        echo "NONE"; return 0
    fi
    if printf '%s\n' "${xl}" | grep -qE '^\[XD\] drives\.txt: external=[0-3] profile=a500_pal(_df1|_df1_df2|_df1_df3)?$'; then
        n=$(printf '%s\n' "${xl}" | sed -n 's/^.*external=\([0-3]\) .*$/\1/p'); prof="${xl##* profile=}"
        case "${n}:${prof}" in 0:a500_pal|1:a500_pal_df1|2:a500_pal_df1_df2|3:a500_pal_df1_df3) ;;
            *) echo "REFUSED: the [XD] line names external=${n} with profile ${prof}"; return 2;; esac
    elif printf '%s\n' "${xl}" | grep -qE '^\[XD\] drives\.txt: .+ - profile a500_pal$'; then
        n=0; prof="a500_pal"
    else
        echo "REFUSED: the [XD] line '${xl}' is in neither of its two forms"; return 2
    fi
    bm=$(grep -a -E '^\[BM\] df[1-3] medium_id=[0-9a-f]{16} ' "${cap}" || true)
    ks=$(printf '%s\n' "${bm}" | sed -n 's/^\[BM\] df\([1-3]\) .*/\1/p' | tr '\n' ' ')
    i=0; k=0
    for id in ${ks}; do
        [ "${id}" -gt "${k}" ] || { echo "REFUSED: the [BM] df lines are not in drive order (df${id} after df${k})"; return 2; }
        [ "${id}" -le "${n}" ] || { echo "REFUSED: a [BM] df${id} line, but the profile ${prof} has ${n} external drive(s)"; return 2; }
        k="${id}"; i=$((i + 1))
    done
    [ "${i}" -eq $# ] || { echo "REFUSED: the capture has ${i} [BM] df line(s) and ${#} extra ADF(s) were given"; return 2; }
    i=0
    for id in ${ks}; do
        i=$((i + 1)); af="${!i}"
        [ -f "${af}" ] || { echo "REFUSED: no such file: ${af}"; return 2; }
        local want got
        want=$(printf '%s\n' "${bm}" | sed -n "s/^\[BM\] df${id} medium_id=\([0-9a-f]\{16\}\) .*/\1/p")
        got=$("${ora}" fnv "${af}" 2>/dev/null)
        [ -n "${got}" ] && [ "${got}" = "${want}" ] || { echo "REFUSED: ADF df${id}: the capture's [BM] df${id} medium_id '${want}', the ADF's ${got:-unreadable}"; return 2; }
        args="${args}"$'\n'"--adf-df${id}"$'\n'"${af}"
    done
    echo "XD ${prof}${args}"; return 0
}

# cut_tail FILE (R0542, the ruling above): the unterminated last line of FILE is moved to FILE.tail, FILE keeps everything before it, and
# the note is printed (status 0); a file that ends with a newline is left alone (status 1). The two lines marked CT-* are the two
# conditions the ruling gives; mutate_cut_tail.sh drops each of them in a scratch copy and the selftest must fail.
cut_tail() {
    local f="$1" last nb first
    [ -s "${f}" ] || return 1
    last=$(tail -c 1 "${f}" | od -An -tx1 | tr -d ' \n')
    [ "${last}" != "0a" ] || return 1                    # CT-UNTERMINATED: only a file that does not end with a newline
    tail -n 1 "${f}" > "${f}.tail"
    head -n -1 "${f}" > "${f}.body"                      # CT-LASTONLY: only the final line
    mv "${f}.body" "${f}"
    nb=$(wc -c < "${f}.tail" | tr -d ' ')
    first=$(head -c 40 "${f}.tail" | tr -c '[:print:]' '?')
    echo "cut tail (power-off), not compared: ${nb} bytes, first characters '${first}'"
    return 0
}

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

# --- 6. R0542 (ADR-0081 D8.5): the [BF] lines of a cores capture ------------
# bf_step CAP MANIFEST NBH ORACLE SCRATCH -> prints "BF: ..." (status 0), a FAIL line (1) or a DAMAGED line (3); NBH is the number of the
# capture's valid [BH] lines (step 2's n): the [BF] lines compared are the valid ones before the NBH-th [BH] line, in capture order.
bf_step() {
    local cap="$1" man="$2" nbh="$3" ora="$4" d="$5" nbf k u dmg why fl
    mkdir -p "${d}/bf"
    # every [BF] line in capture order: its index among the [BF] lines, whether it precedes the nbh-th [BH] line, its field count and
    # fields; its text before the last space goes to bf/pre.<i> for oracle fnv (the way step 2 makes pre.j for [BH])
    awk -v d="${d}/bf" -v nbh="${nbh}" '
        BEGIN { i = 0; h = 0 }
        /^\[BH\] / { h++; next }
        /^\[BF\] / {
            n = split($0, f, " "); pre = $0; sub(/ [^ ]*$/, "", pre)
            printf "%s", pre > (d "/pre." i); close(d "/pre." i)
            printf "%d %d %d %s %s %s %s\n", i, (h < nbh ? 1 : 0), n, (n >= 2 ? f[2] : "-"), (n >= 3 ? f[3] : "-"), (n >= 4 ? f[4] : "-"), (n >= 5 ? f[5] : "-") > (d "/meta")
            i++
        }
        END { close(d "/meta") }
    ' "${cap}"
    [ -f "${d}/bf/meta" ] || : > "${d}/bf/meta"
    nbf=$(wc -l < "${d}/bf/meta")
    if [ "${nbf}" -gt 0 ]; then
        for ((k = 0; k < nbf; k++)); do printf '%s\n' "${d}/bf/pre.${k}"; done | xargs -d '\n' "${ora}" fnv > "${d}/bf/fnv" \
            || { echo "REFUSED: oracle fnv failed on the capture's [BF] lines"; return 2; }
    else
        : > "${d}/bf/fnv"
    fi
    # the run of valid lines, the comparison of those before the last valid [BH], the count of those after it
    grep '^F ' "${man}" | awk '{ print $3, $6 }' > "${d}/bf/host"
    paste -d ' ' "${d}/bf/meta" "${d}/bf/fnv" | awk -v hostf="${d}/bf/host" '
        BEGIN { nh = 0; while ((getline l < hostf) > 0) { split(l, x, " "); hh[nh] = x[1]; hl[nh] = x[2]; nh++ }
                v = 0; cmp = 0; after = 0; dmg = ""; fail = "" }
        {
            i = $1; before = $2; nf = $3; n = $4; hs = $5; ln = $6; chk = $7; fnv = $8
            if (nf != 5 || n !~ /^[0-9]+$/ || hs !~ /^[0-9a-f]{16}$/ || ln !~ /^[0-9]+$/ || chk !~ /^[0-9a-f]{16}$/) { dmg = "DAMAGED at [BF] " v ": the line after [BF] " (v - 1) " is not a [BF] line of five fields"; exit }
            if (chk != fnv) { dmg = "DAMAGED at [BF] " v ": its check " chk " is not the text'"'"'s " fnv; exit }
            if (n + 0 != v) { dmg = "DAMAGED at [BF] " v ": the line carries ordinal " n " (a lost or repeated line)"; exit }
            if (before) {
                if (v >= nh) { fail = "FAIL at [BF] " v ": the host run has only " nh " F lines"; exit }
                if (hs != hh[v] || ln + 0 != hl[v] + 0) { fail = "FAIL at [BF] " v ": board " hs " " ln ", host " hh[v] " " hl[v]; exit }
                cmp++
            } else after++
            v++
        }
        END {
            if (fail != "") { print "F " fail; exit }
            if (dmg == "" && v == 0) dmg = "DAMAGED at [BF] 0: no valid [BF] line in a cores capture"
            if (dmg != "") { print "D " dmg " - [BF] 0.." (v - 1) " valid, " cmp " compared equal"; exit }
            print "P BF: " cmp " lines equal, " after " not compared"
        }' > "${d}/bf/verdict"
    case "$(cut -c1 "${d}/bf/verdict")" in
        P) cut -c3- "${d}/bf/verdict"; return 0;;
        F) cut -c3- "${d}/bf/verdict"; return 1;;
        D) cut -c3- "${d}/bf/verdict"; return 3;;
    esac
    echo "REFUSED: the [BF] step produced no verdict"; return 2
}

# R0592 (ADR-0097 D8, KS-5.4e, AT-9): THE FULL DIGEST. An R0592 image reads the ROM from the card and prints, once the file is accepted,
# `[KSROM] ok size=262144 sha256=<64 hex> rom="..." read_us=<n> hash_us=<n>`. When the capture holds that line, its 64 hex must equal the full
# sha256 of the ROM argument (the banner's 16-hex prefix check stands as well); a capture without a [KSROM] ok line (every pre-R0592 image) is
# not refused here. Prints the refusal text, or nothing.
ksrom_refusal() {   # ksrom_refusal <capture> <ROM's full sha256>
    local l d
    l=$(grep -a -m1 '^\[KSROM\] ok ' "$1" || true)
    [ -n "${l}" ] || return 0
    d=$(printf '%s\n' "${l}" | sed -n 's/^\[KSROM\] ok size=[0-9]* sha256=\([0-9a-f]\{64\}\)\( .*\)\{0,1\}$/\1/p')
    if [ -z "${d}" ]; then echo "KSROM: the capture's [KSROM] ok line has no 64-hex sha256"
    elif [ "${d}" != "$2" ]; then echo "KSROM: the capture's sha256 ${d}, the ROM's $2"; fi
    return 0
}

# --selftest (R0542, SPEC 4.4): the [BF] step on synthetic captures built here, against a synthetic host manifest; the hashes of the
# synthetic rows are computed here (FNV-1a 64 over (vpos, units, colour[units]) as refexport.c folds them) and the check words by the
# same oracle fnv the step uses (ORACLE, default build/oracle).
if [ "${1:-}" = "--selftest" ]; then
    [ -x "${OR}" ] || { echo "REFUSED: no oracle at ${OR} (set ORACLE)"; exit 2; }
    ST="$(mktemp -d "${TMPDIR:-/tmp}/board_compare_st.XXXXXX")" || exit 2
    trap 'rm -rf "${ST}"' EXIT
    pc_header /dev/ttyUSB0 > "${ST}/pc.hdr"
    python3 -I -B - "${ST}" <<'PYEOF' || { echo "REFUSED: the synthetic captures could not be built"; exit 2; }
import struct, sys, os
d = sys.argv[1]
def fnv(h, b):
    for x in b:
        h ^= x; h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h
INIT = 0xcbf29ce484222325          # FNV-1a's offset basis: the check word's, as [BH]'s
FRAME_INIT = 1469598103934665603  # the exporter's frame hash starts here (refexport.h RX_FNV_INIT), and so does the board's
def field(k, wrong=False):
    """a synthetic field k: rows of varying units (1..456, then 908), a row at vpos 0, one with the RESET flag (vpos taken as 0)"""
    h, n = FRAME_INIT, 0
    rows = [(0, 1 + (k % 7), 0)] + [(v, 1 + ((v * 37 + k) % 456), 1 if v == 100 else 0) for v in range(1, 40)] + [(40, 908, 0)]
    for (vpos, units, flags) in rows:
        col = [((vpos * 131 + i * 7 + k) & 0xFFF) for i in range(units)]
        if wrong and vpos == 20 and units > 3:
            col[3] ^= 0x001                                   # one wrong colour word
        vp = 0 if flags & 1 else vpos
        h = fnv(h, struct.pack("<H", vp)); h = fnv(h, struct.pack("<H", units)); h = fnv(h, b"".join(struct.pack("<H", c) for c in col)); n += 1
    return h, n
def bf(i, h, n):
    t = "[BF] %d %016x %d" % (i, h, n)
    return t + " %016x" % fnv(INIT, t.encode())
host = [field(k) for k in range(12)]
with open(os.path.join(d, "host.manifest"), "w") as f:
    f.write("# aminds refexport v1\ncolumns F field frame_hash audio_hash samples lines same_as_previous\n")
    for k, (h, n) in enumerate(host):
        f.write("F %d %016x %016x 0 %d 0\n" % (k, h, 0xcbf29ce484222325, n))   # the audio hash is not read by step 6
BAN_C = "=== Aminds IMAGE: r0542-bench-h [layout=default kickstart=yes smp=on smp-cores=on disk=x.adf board-hash=on id=selftest] ==="
BAN_0 = "=== Aminds IMAGE: r0522-hash [layout=default kickstart=yes disk=x.adf board-hash=on id=selftest] ==="
def cap(name, banner, lines):
    open(os.path.join(d, name), "w").write("\n".join([banner] + lines) + "\n")
def body(bfs):   # [BF] k before [BH] k (the step's order), 10 [BH] lines, then two [BF] lines after the last [BH]
    out = []
    for k in range(12):
        if k < len(bfs): out.append(bfs[k])
        if k < 10: out.append("[BH] %d ..." % k)
    return out
good = [bf(k, h, n) for k, (h, n) in enumerate(host)]
cap("golden", BAN_C, body(good))
flip = list(good); t = flip[4].split(" "); t[2] = ("0" if t[2][0] != "0" else "1") + t[2][1:]; t2 = " ".join(t[:4]); flip[4] = t2 + " %016x" % fnv(INIT, t2.encode())
cap("flip", BAN_C, body(flip))                                      # a flipped hash digit, re-checked: a divergence at [BF] 4
wrong = list(good); h6, n6 = field(6, wrong=True); wrong[6] = bf(6, h6, n6)
cap("wrong", BAN_C, body(wrong))                                    # the board's rows carry one wrong colour word in field 6
dmg = list(good); dmg[3] = dmg[3][:-1] + ("0" if dmg[3][-1] != "0" else "1")
cap("damaged", BAN_C, body(dmg))                                    # one byte of [BF] 3 changed: damage, never FAIL
lost = [x for k, x in enumerate(good) if k != 5]
cap("lost", BAN_C, body(lost))                                      # [BF] 5 lost: a gap in n
cap("nobf", BAN_C, body([]))                                        # a cores capture with its [BF] lines removed
cap("r0522", BAN_0, body([]))                                       # an R0522 capture: no smp-cores=on, no step
def raw(name, banner, lines, tail):   # the ruling's cases: the lines, then a final piece that may or may not end with a newline
    open(os.path.join(d, name), "w").write("\n".join([banner] + lines) + "\n" + tail)
raw("cut", BAN_C, body(good), "[BF] 12 0123abcd")                    # an unterminated cut [BF] tail: set aside, the 12 lines before it compared
raw("cutnl", BAN_C, body(good), "[BF] 12 0123abcd\n")               # the same tail with its newline: a complete damaged line
midc = list(good); midc[5] = midc[5][:14]
raw("cutmid", BAN_C, body(midc), "")                                # a cut line in the middle (terminated): damaged
pen = list(good[:11]) + [good[11][:14]]
raw("cut2", BAN_C, body(pen), "[BF] 12 0123abcd")                   # the line before the tail is cut too: only the tail may be set aside
raw("r0522cut", BAN_0, body([]), "[BF] 12 0123")
PCH = open(os.path.join(d, "pc.hdr")).read()
PCT = "\nTerminating...\nSkipping tty reset...\nThanks for using picocom\n"   # picocom's closing block, with the newline it prints before it
def pico(name, banner, lines, tail, trailer=PCT, header=PCH, mid=""):   # a picocom capture: its header, the board's text (mid: a picocom-looking block inside), its trailer
    ls = list(lines)
    if mid: ls = ls[:2] + [mid.rstrip("\n")] + ls[2:]
    open(os.path.join(d, name), "w").write(header + "\n".join([banner] + ls) + "\n" + tail + trailer)
pico("pico", BAN_C, body(good), "[BF] 12 0123abcd")                   # D1: header and trailer removed, then the cut tail set aside
pico("picot", BAN_C, body(good), "", trailer="\n" + PCT.lstrip("\n"))  # a board line that ended with its newline, then picocom's own newline and block
pico("picoafter", BAN_C, body(good), "[BF] 12 0123abcd\nFOO\n", trailer=PCT)   # a board-made line after the cut: not picocom's text
pico("picoinex", BAN_C, body(good), "[BF] 12 0123abcd", trailer=PCT.replace("picocom\n", "picocom2\n"))   # a closing line that is not exactly picocom's
pico("picoinex2", BAN_C, body(good), "[BF] 12 0123abcd", trailer=PCT.replace("reset...\n", "reset..!\n"))   # a closing block whose middle line is not exactly picocom's
pico("picohinex", BAN_C, body(good), "[BF] 12 0123abcd", header=PCH.replace("115200", "9600"))               # a header line that is not exactly picocom's
pico("picomid", BAN_C, body(good), "", header="", trailer="", mid=PCH + PCT.lstrip("\n"))                               # picocom's text in the middle: board lines                    # a non-cores capture with an unterminated tail: read as before, no set-aside
PYEOF
    SFAIL=0
    st_case() {   # st_case <name> <want status> <want text> [<want note: text, or "none">] [<a text the note must not hold>]
        local out rc note=""
        if ! grep -q ' smp-cores=on' "${ST}/$1"; then out="(no step)"; rc=0
        else
            cp "${ST}/$1" "${ST}/cut.$1"
            note=$(picocom_strip "${ST}/cut.$1"; cut_tail "${ST}/cut.$1")
            out=$(bf_step "${ST}/cut.$1" "${ST}/host.manifest" 10 "${OR}" "${ST}/w.$1"); rc=$?
        fi
        if [ -n "${5:-}" ] && printf '%s\n' "${note}" | grep -qF -- "$5"; then echo "  [FAIL] selftest $1: the note '${note}' holds '$5'"; SFAIL=$((SFAIL + 1)); return; fi
        if [ -n "${4:-}" ]; then
            if [ "$4" = none ]; then [ -z "${note}" ] || { echo "  [FAIL] selftest $1: a note '${note}' where none is due"; SFAIL=$((SFAIL + 1)); return; }
            else printf '%s\n' "${note}" | grep -qF -- "$4" || { echo "  [FAIL] selftest $1: note '${note}' (want '$4')"; SFAIL=$((SFAIL + 1)); return; }; fi
        fi
        if [ "${rc}" -eq "$2" ] && printf '%s\n' "${out}" | grep -qF -- "$3"; then echo "  [PASS] selftest $1: ${note:+${note}; }${out}"
        else echo "  [FAIL] selftest $1: status ${rc} (want $2), '${out}' (want '$3')"; SFAIL=$((SFAIL + 1)); fi
    }
    echo "=== board_compare.sh --selftest: step 6, the [BF] lines (R0542, ADR-0081 D8.5) ==="
    st_case golden 0 "BF: 10 lines equal, 2 not compared" none
    st_case flip 1 "FAIL at [BF] 4: board"
    st_case wrong 1 "FAIL at [BF] 6: board"
    st_case damaged 3 "DAMAGED at [BF] 3: its check"
    st_case lost 3 "DAMAGED at [BF] 5: the line carries ordinal 6"
    st_case nobf 3 "DAMAGED at [BF] 0: no valid [BF] line in a cores capture"
    st_case r0522 0 "(no step)"
    st_case cut 0 "BF: 10 lines equal, 2 not compared" "cut tail (power-off), not compared: 16 bytes, first characters '[BF] 12 0123abcd'"
    st_case cutnl 3 "DAMAGED at [BF] 12: the line after [BF] 11 is not a [BF] line of five fields" none
    st_case cutmid 3 "DAMAGED at [BF] 5: the line after [BF] 4 is not a [BF] line of five fields" none
    st_case cut2 3 "DAMAGED at [BF] 11: the line after [BF] 10 is not a [BF] line of five fields" "not compared: 16 bytes"
    st_case r0522cut 0 "(no step)" none
    st_case pico 0 "BF: 10 lines equal, 2 not compared" "cut tail (power-off), not compared: 16 bytes"
    st_case pico 0 "BF: 10 lines equal, 2 not compared" "picocom header removed (not board output): 26 lines"
    st_case picot 0 "BF: 10 lines equal, 2 not compared" "picocom trailer removed (not board output)" "cut tail"
    st_case picoafter 3 "DAMAGED at [BF] 12: the line after [BF] 11 is not a [BF] line of five fields" "picocom trailer removed (not board output)" "cut tail"
    st_case picoinex 3 "DAMAGED at [BF] 12: the line after [BF] 11 is not a [BF] line of five fields" "picocom header removed (not board output)" "picocom trailer"
    st_case picoinex2 3 "DAMAGED at [BF] 12: the line after [BF] 11 is not a [BF] line of five fields" "picocom header removed (not board output)" "picocom trailer"
    st_case picohinex 0 "BF: 10 lines equal, 2 not compared" "picocom trailer removed (not board output)" "picocom header"
    st_case picomid 0 "BF: 10 lines equal, 2 not compared" none "picocom"
    # R0571 (spec 8.3): the XD step on synthetic captures and two synthetic ADFs (their FNV-1a by the oracle)
    echo "=== board_compare.sh --selftest: the XD step (R0571, ADR-0092 D8.4) ==="
    head -c 901120 /dev/zero > "${ST}/x1.adf"; { head -c 901119 /dev/zero; printf 'Y'; } > "${ST}/x2.adf"
    F1=$("${OR}" fnv "${ST}/x1.adf"); F2=$("${OR}" fnv "${ST}/x2.adf"); F0="0123456789abcdef"
    BANX="=== Aminds IMAGE: r0571-xd [layout=default kickstart=yes disk=x.adf board-hash=on id=selftest] ==="
    printf '%s\n' "[XD] drives.txt: external=1 profile=a500_pal_df1" "${BANX}" "[BM] medium_id=${F0} insert_us=5" "[BM] df1 medium_id=${F1} insert_us=6" > "${ST}/xd1"
    printf '%s\n' "[XD] drives.txt: line 3: unknown keyword - profile a500_pal" "${BANX}" "[BM] medium_id=${F0} insert_us=5" > "${ST}/xdref"
    printf '%s\n' "[XD] drives.txt: external=2 profile=a500_pal_df1_df2" "${BANX}" "[BM] df1 medium_id=${F1} insert_us=6" > "${ST}/xdnodf0"
    printf '%s\n' "[XD] drives.txt: external=2 profile=a500_pal_df1" "${BANX}" "[BM] medium_id=${F0} insert_us=5" > "${ST}/xdmis"
    printf '%s\n' "[XD] drives.txt: external=1 profile=a500_pal_df1" "${BANX}" "[BM] medium_id=${F0} insert_us=5" > "${ST}/xdnobm"
    printf '%s\n' "${BANX}" "[BM] medium_id=${F0} insert_us=5" > "${ST}/noxd"
    xd_case() {   # xd_case <name> <want status> <want text> [ADFs...]
        local nm="$1" ws="$2" wt="$3" out rc; shift 3
        out=$(xd_step "${ST}/${nm}" "${OR}" "$@"); rc=$?
        if [ "${rc}" -eq "${ws}" ] && [ "${out}" = "${wt}" ]; then echo "  [PASS] selftest xd ${nm}: $(printf '%s' "${out}" | tr '\n' ' ')"
        else echo "  [FAIL] selftest xd ${nm}: status ${rc} (want ${ws}), '${out}' (want '${wt}')"; SFAIL=$((SFAIL + 1)); fi
    }
    xd_case xd1 0 "XD a500_pal_df1"$'\n'"--adf-df1"$'\n'"${ST}/x1.adf" "${ST}/x1.adf"
    xd_case xdref 0 "XD a500_pal"
    xd_case xdmis 2 "REFUSED: the [XD] line names external=2 with profile a500_pal_df1"
    xd_case xdnobm 2 "REFUSED: the capture has 0 [BM] df line(s) and 1 extra ADF(s) were given" "${ST}/x1.adf"
    xd_case xd1 2 "REFUSED: ADF df1: the capture's [BM] df1 medium_id '${F1}', the ADF's ${F2}" "${ST}/x2.adf"
    xd_case xd1 2 "REFUSED: the capture has 1 [BM] df line(s) and 0 extra ADF(s) were given"
    xd_case noxd 0 "NONE"
    xd_case noxd 2 "REFUSED: 1 extra ADF argument(s) with a capture that has no [XD] line" "${ST}/x1.adf"
    # an XD capture with no DF0 [BM] line (DF0's power-on load failed, C-3 a): the XD step accepts it and the existing DF0 check refuses it
    xd_case xdnodf0 0 "XD a500_pal_df1_df2"$'\n'"--adf-df1"$'\n'"${ST}/x1.adf" "${ST}/x1.adf"
    if [ -z "$(grep -a -m1 '^\[BM\] medium_id=' "${ST}/xdnodf0" || true)" ]; then echo "  [PASS] selftest xd xdnodf0: no DF0 [BM] line, so the DF0 check refuses it"
    else echo "  [FAIL] selftest xd xdnodf0: a DF0 [BM] line was found"; SFAIL=$((SFAIL + 1)); fi
    # R0592 (ADR-0097, KS-5.4e, AT-9): the [KSROM] ok line's full digest against the ROM's (synthetic digests: no ROM is read here)
    echo "=== board_compare.sh --selftest: the [KSROM] full digest (R0592, ADR-0097 KS-5.4e) ==="
    D1=$(printf 'a%.0s' $(seq 1 64)); D2=$(printf 'b%.0s' $(seq 1 64))
    printf '%s\n' "[KSROM] path=/aminds/ROM/Kickstart_A500.ROM" "[KSROM] ok size=262144 sha256=${D1} rom=\"Kickstart 1.3 rev 34.5 A500\" read_us=1 hash_us=2" > "${ST}/ks_ok"
    printf '%s\n' "[KSROM] ok size=262144 sha256=${D1} rom=\"x\" read_us=1 hash_us=2" | sed 's/sha256=a*/sha256=aaaa/' > "${ST}/ks_short"
    printf '%s\n' "=== Aminds IMAGE: x [kickstart=yes] ===" > "${ST}/ks_none"
    ks_case() {   # ks_case <capture> <ROM digest> <want: ok | refused> <label>
        local out; out=$(ksrom_refusal "${ST}/$1" "$2")
        if { [ "$3" = ok ] && [ -z "${out}" ]; } || { [ "$3" = refused ] && [ -n "${out}" ]; }; then echo "  [PASS] selftest ksrom $4: ${out:-no refusal}"
        else echo "  [FAIL] selftest ksrom $4: '${out}' (want $3)"; SFAIL=$((SFAIL + 1)); fi
    }
    ks_case ks_ok "${D1}" ok "the digest equals the ROM's"
    ks_case ks_ok "${D2}" refused "a capture whose [KSROM] digest differs from the ROM's is REFUSED"
    ks_case ks_short "${D1}" refused "a [KSROM] ok line without 64 hex is REFUSED"
    ks_case ks_none "${D1}" ok "a capture with no [KSROM] line (a pre-R0592 image) is not refused here; the banner's 16-hex check stands"
    echo "selftest: $((12 + 8 + 10 + 4 - SFAIL)) of 34 cases as declared"
    [ "${SFAIL}" -eq 0 ] && exit 0 || exit 1
fi

[ $# -ge 3 ] && [ $# -le 6 ] || refuse "usage: board_compare.sh CAPTURE ROM ADF [DF1_ADF [DF2_ADF [DF3_ADF]]]"
CAP="$1"; ROM="$2"; ADF="$3"; shift 3
for f in "${CAP}" "${ROM}" "${ADF}"; do [ -f "$f" ] || refuse "no such file: $f"; done
[ -x "${RX}" ] || refuse "no exporter at ${RX} (set REFEXPORT_NEW)"
[ -x "${OR}" ] || refuse "no oracle at ${OR} (set ORACLE)"

TMP="$(mktemp -d "${TMPDIR:-/tmp}/board_compare.XXXXXX")" || refuse "cannot make a scratch directory"
trap 'rm -rf "${TMP}"' EXIT
# CR and NUL are dropped: the board emits neither inside a line, and a
# receiver's framing error inserts a NUL (the first sitting's capture, R0522
# Gate 4); every kept byte stays under the [BH] <check>.
tr -d '\r\000' < "${CAP}" > "${TMP}/cap"
# R0542, the ruling in the header: a cores capture's unterminated last line is the cut of the power-off (cores captures only)
# and, first, D1 (picocom_strip above): picocom's own header and closing block are not board output
if grep -a -m1 '^=== Aminds IMAGE: ' "${TMP}/cap" | grep -q ' smp-cores=on'; then picocom_strip "${TMP}/cap"; cut_tail "${TMP}/cap" || true; fi
XDA=()   # R0571 (spec 8.2): the XD replay's extra arguments; empty, and nothing else changes, for a capture without an [XD] line
XDS=$(xd_step "${TMP}/cap" "${OR}" "$@") || { echo "${XDS}"; exit 2; }
if [ "${XDS}" != NONE ]; then
    RX="${REFEXPORT_XD:-${ROOT}/build/refexport_xd}"
    mapfile -t XDA < <(printf '%s\n' "${XDS}" | tail -n +2)
    XDA=(--machine-profile "$(printf '%s\n' "${XDS}" | head -1 | cut -c4-)" "${XDA[@]}")
    [ -x "${RX}" ] || refuse "no exporter at ${RX} (set REFEXPORT_XD)"
fi

# --- 1. provenance ------------------------------------------------------
BAN=$(grep -a -m1 '^=== Aminds IMAGE: ' "${TMP}/cap" || true)
ID=$(printf '%s\n' "${BAN}" | sed -n 's/.* board-hash=on id=\([^] ]*\).*/\1/p')
[ -n "${ID}" ] || refuse "build id: the capture carries no hash-image banner (board-hash=on id=...)"
XID=$("${RX}" --version 2>/dev/null | sed -n 's/^refexport id=//p')
[ "${ID}" = "${XID}" ] || refuse "build id: the capture's ${ID}, the exporter's ${XID:-none}"
case "${ID}" in
    *-dirty)
        [ "${AMINDS_BOARD_COMPARE_ALLOW_DIRTY:-0}" = "1" ] || refuse "build id: ${ID} is a dirty build"
        echo "note: dirty build ${ID} accepted (AMINDS_BOARD_COMPARE_ALLOW_DIRTY=1)"
        NOTADM=" - NOT ADMISSIBLE (dirty build)";;
esac
RPRE=$(grep -a -m1 'Kickstart 1.3 cold start' "${TMP}/cap" | sed -n 's/.* sha256 \([0-9a-f]\{16\}\)\.\.\..*/\1/p')
RSHA=$(sha256sum "${ROM}" | cut -c1-16)
[ -n "${RPRE}" ] && [ "${RPRE}" = "${RSHA}" ] || refuse "ROM: the capture's sha256 prefix '${RPRE}', the ROM's ${RSHA}"
KSR=$(ksrom_refusal "${TMP}/cap" "$(sha256sum "${ROM}" | cut -d' ' -f1)")   # R0592 (KS-5.4e): the full digest, when the capture carries the card's [KSROM] ok line
[ -z "${KSR}" ] || refuse "ROM: ${KSR}"
BM=$(grep -a -m1 '^\[BM\] medium_id=' "${TMP}/cap" | sed -n 's/^\[BM\] medium_id=\([0-9a-f]\{16\}\) .*/\1/p')
AF=$("${OR}" fnv "${ADF}" 2>/dev/null)
[ -n "${BM}" ] && [ "${BM}" = "${AF}" ] || refuse "ADF: the capture's [BM] medium_id '${BM}', the ADF's ${AF:-unreadable}"

# --- 2. the [BH] lines and their spans -----------------------------------
# One pass: for the j-th [BH] line, its text before the check (pre.j), the
# concatenation of the [BI]/[BK] lines since the previous [BH] (span.j), and a
# meta line: j, the [BH] fields, the span's [BI] and [BK] counts, its
# "unsupported" records and its first [BK] key.
mkdir -p "${TMP}/s"
awk -v d="${TMP}/s" '
    function flush_meta(line,   n, f, i, pre) {
        n = split(line, f, " ")
        pre = line; sub(/ [^ ]*$/, "", pre)
        printf "%s", pre > (d "/pre." j); close(d "/pre." j)
        printf "%s", span > (d "/span." j); close(d "/span." j)
        # j nf index frame serial barriers bi_count bi_digest bk_count drops fold check | bi bk uns firstbk
        printf "%d %d", j, n > (d "/meta")
        for (i = 2; i <= 11; i++) printf " %s", (i <= n ? f[i] : "-") > (d "/meta")
        printf " %d %d %d %s\n", nbi, nbk, nuns, (fbk == "" ? "-" : fbk) > (d "/meta")
        j++; span = ""; nbi = 0; nbk = 0; nuns = 0; fbk = ""
    }
    BEGIN { j = 0; span = ""; nbi = 0; nbk = 0; nuns = 0; fbk = "" }
    /^\[BI\] / { span = span $0; nbi++; if ($0 ~ / unsupported$/) nuns++; next }
    /^\[BK\] / { span = span $0; nbk++; if (fbk == "") { fbk = $2 }; next }
    /^\[BH\] / { flush_meta($0); next }
    END { close(d "/meta") }
' "${TMP}/cap"
[ -f "${TMP}/s/meta" ] || : > "${TMP}/s/meta"
NBH=$(wc -l < "${TMP}/s/meta")
if [ "${NBH}" -gt 0 ]; then
    for ((j = 0; j < NBH; j++)); do printf '%s\n%s\n' "${TMP}/s/pre.$j" "${TMP}/s/span.$j"; done \
        | xargs -d '\n' "${OR}" fnv > "${TMP}/s/fnv" || refuse "oracle fnv failed on the capture's lines"
    paste -d ' ' - - < "${TMP}/s/fnv" > "${TMP}/s/fnv2"
else
    : > "${TMP}/s/fnv2"
fi
# n, and why the run ended
read -r N WHY < <(paste -d ' ' "${TMP}/s/meta" "${TMP}/s/fnv2" | awk '
    BEGIN { n = 0; why = "end" }
    {
        j = $1; nf = $2; idx = $3; frame = $4; ser = $5; bars = $6; bic = $7; bid = $8; bkc = $9; drops = $10; fold = $11; chk = $12
        nbi = $13; nbk = $14; nuns = $15; fbk = $16; hpre = $17; hspan = $18
        if (nf != 11 || chk != hpre)          { why = "damage:[BH] line " j " fails its check"; exit }
        if (idx != n)                          { why = "damage:index " idx " where " n " was due"; exit }
        if (drops != 0)                        { why = "damage:the board dropped " drops " [BI] line(s)"; exit }
        if (nuns != 0)                         { why = "damage:" nuns " unsupported record(s)"; exit }
        if (bic != nbi || bkc != nbk || bid != hspan) { why = "damage:the lines vouched by [BH] " idx " do not match (counts " nbi "/" bic " [BI], " nbk "/" bkc " [BK])"; exit }
        if (nbk != 0)                          { why = "bk:" fbk; exit }
        n++
    }
    END { print n, why }')
DAMAGE=""; STOP=""
case "${WHY}" in
    damage:*) DAMAGE="${WHY#damage:}";;
    bk:*)     STOP="${WHY#bk:}"; STOP="${STOP%%:*}";;
esac
if [ -n "${DAMAGE}" ]; then
    echo "DAMAGED at field ${N}: ${DAMAGE} - fields 0..$((N - 1)) compared"
fi
if [ "${N}" -eq 0 ]; then
    if [ -n "${STOP}" ]; then echo "PASS over 0 fields, comparison stopped at [BK] at field ${STOP}${NOTADM}"; exit 0; fi
    [ -n "${DAMAGE}" ] || echo "DAMAGED at field 0: no valid [BH] line"
    exit 3
fi

# --- 3. the script: exactly the [BI] lines preceding [BH] n-1 --------------
awk -v last="$((N - 1))" '
    /^\[BH\] / { if (j == last) exit; j++; next }
    /^\[BI\] / { sub(/^\[BI\] /, ""); print }
' "${TMP}/cap" > "${TMP}/script"
NS=$(wc -l < "${TMP}/script")

# --- 4. the replay ---------------------------------------------------------
F=$((N + 2)); TRY=0
while :; do
    "${RX}" --rom "${ROM}" --adf "${ADF}" "${XDA[@]}" --fields "${F}" --script "${TMP}/script" \
            --barriers "${TMP}/host.ambar" --out "${TMP}/host.manifest" 2> "${TMP}/host.log" \
        || refuse "replay: the exporter failed ($(tail -1 "${TMP}/host.log"))"
    "${OR}" barriers --fold-fields "${TMP}/host.ambar" > "${TMP}/host.folds" || refuse "replay: oracle --fold-fields failed"
    COMPLETE=$(( $(wc -l < "${TMP}/host.folds") - 1 ))
    [ "${COMPLETE}" -ge $((N + 1)) ] && break
    TRY=$((TRY + 1))
    if [ "${TRY}" -gt 8 ]; then
        echo "FAIL at field ${COMPLETE}: the host run closed only ${COMPLETE} complete field partitions in ${F} fields, the board ${N}"
        exit 1
    fi
    F=$((F + (N + 1 - COMPLETE) + 2))
done
if grep -q 'SKIPPED-late' "${TMP}/host.manifest"; then
    K=$(grep -m1 'SKIPPED-late' "${TMP}/host.manifest" | awk '{print $2}')
    echo "FAIL at field ${K}: the host run skipped a script event as late"; exit 1
fi
EMIS=$(paste -d ' ' <(grep '^E ' "${TMP}/host.manifest" | awk '{print $2 ":" $3}') <(awk '{print $1}' "${TMP}/script") \
       | awk '{ h = ($1 == "" ? "-" : $1); b = ($2 == "" ? "-" : $2); if (NF < 2 || h != b) { print NR - 1, h, b; exit } }')
NE=$(grep -c '^E ' "${TMP}/host.manifest" || true)
if [ "${NE}" -ne "${NS}" ] || [ -n "${EMIS}" ]; then
    read -r EI EH EB <<< "${EMIS:-? - -}"
    K="${EB%%:*}"; [ "${K}" = "-" ] && K="${EH%%:*}"
    echo "FAIL at field ${K}: script event ${EI} is at ${EB} on the board and was applied at ${EH} on the host (${NE} of the script's ${NS} events applied)"
    exit 1
fi

# --- 5. the first n fields, by index -------------------------------------
DIFF=$(paste -d ' ' <(awk '$2 == 11 {print $3, $4, $5, $6, $11}' "${TMP}/s/meta" | head -n "${N}") <(head -n "${N}" "${TMP}/host.folds") \
       | awk '{ if ($1 != $6 || $2 != $7 || $3 != $8 || $4 != $9 || $5 != $10) { print $1 " board (frame " $2 ", serial " $3 ", " $4 " barriers, fold " $5 ") host (frame " $7 ", serial " $8 ", " $9 " barriers, fold " $10 ")"; exit } }')
if [ -n "${DIFF}" ]; then
    echo "FAIL at field ${DIFF%% *}: ${DIFF#* }"
    exit 1
fi
BFDMG=0
if printf '%s\n' "${BAN}" | grep -q ' smp-cores=on'; then   # 6. R0542 (ADR-0081 D8.5): the [BF] lines, cores captures only
    bf_step "${TMP}/cap" "${TMP}/host.manifest" "${N}" "${OR}" "${TMP}"
    case $? in
        0) ;;
        3) BFDMG=1;;
        1) exit 1;;
        *) exit 2;;
    esac
fi
if [ -n "${STOP}" ]; then
    echo "PASS over ${N} fields, comparison stopped at [BK] at field ${STOP} (script ${NS} events, host ${F} fields)${NOTADM}"
else
    echo "PASS over ${N} fields (script ${NS} events, host ${F} fields)${NOTADM}"
fi
[ -n "${DAMAGE}" ] && exit 3
[ "${BFDMG}" -eq 1 ] && exit 3   # R0542: a damaged [BF] run, after the comparison of the lines before it
exit 0
