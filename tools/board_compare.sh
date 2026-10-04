#!/usr/bin/env bash
#
# tools/board_compare.sh CAPTURE ROM ADF
#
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
# OUTPUT, one verdict:
#   PASS over n fields[, comparison stopped at [BK] at field F]   exit 0
#   FAIL at field k: ...      (a blocking defect, ADR-0070 D6)     exit 1
#   REFUSED: ...              (build id, ROM, ADF, usage)          exit 2
# and, when damage ended the run of valid lines, a line
#   DAMAGED at field k: ...   before the verdict over 0..k-1;      exit 3
#                             (exit 1 if that comparison FAILs)
#
# Environment: REFEXPORT_NEW, ORACLE (default build/refexport_new,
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
[ $# -eq 3 ] || refuse "usage: board_compare.sh CAPTURE ROM ADF"
CAP="$1"; ROM="$2"; ADF="$3"
for f in "${CAP}" "${ROM}" "${ADF}"; do [ -f "$f" ] || refuse "no such file: $f"; done
[ -x "${RX}" ] || refuse "no exporter at ${RX} (set REFEXPORT_NEW)"
[ -x "${OR}" ] || refuse "no oracle at ${OR} (set ORACLE)"

TMP="$(mktemp -d "${TMPDIR:-/tmp}/board_compare.XXXXXX")" || refuse "cannot make a scratch directory"
trap 'rm -rf "${TMP}"' EXIT
# CR and NUL are dropped: the board emits neither inside a line, and a
# receiver's framing error inserts a NUL (the first sitting's capture, R0522
# Gate 4); every kept byte stays under the [BH] <check>.
tr -d '\r\000' < "${CAP}" > "${TMP}/cap"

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
    "${RX}" --rom "${ROM}" --adf "${ADF}" --fields "${F}" --script "${TMP}/script" \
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
if [ -n "${STOP}" ]; then
    echo "PASS over ${N} fields, comparison stopped at [BK] at field ${STOP} (script ${NS} events, host ${F} fields)${NOTADM}"
else
    echo "PASS over ${N} fields (script ${NS} events, host ${F} fields)${NOTADM}"
fi
[ -n "${DAMAGE}" ] && exit 3
exit 0
