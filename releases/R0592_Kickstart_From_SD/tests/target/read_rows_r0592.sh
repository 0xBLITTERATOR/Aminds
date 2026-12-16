#!/usr/bin/env bash
#
# read_rows_r0592.sh - R0592 Gate 3 (ADR-0097; spec section 14, KS-8): the UART reader of the sitting's rows 1-3. Reads only text lines of the capture (no ROM byte is read or printed).
#   usage: read_rows_r0592.sh <row 1|2|3> <capture>
#   row 1 (H with the ROM on the card; the board hash itself is read by tools/board_compare.sh): PASS iff `[KSROM] ok size=262144 sha256=<64 hex>` and the banner
#         `Kickstart 1.3 cold start ... (checked at run time)` and no `[KSROM] REFUSED`.
#   row 2 (shipped F, the file removed): PASS iff `[KSROM] REFUSED absent`, the COMPLETE `[KSROM] STOPPED: ... Halting.` line, no Kickstart banner, no [XD] line.
#   row 3 (shipped F, the file put back): PASS iff `[KSROM] ok` and the banner and no `[KSROM] REFUSED`.
# The verdict names its cause: PASS | FAIL <token>. Tokens: WRONG-CAUSE-<card|size|unknown|read|absent> (a refusal other than the one set up), FILE-STILL-THERE (row 2 saw the ROM accepted),
# NOT-PUT-BACK (row 3 saw absent), NO-STOPPED (the STOPPED line missing or cut), BANNER-AFTER-REFUSAL, XD-AFTER-REFUSAL, NO-KSROM (no [KSROM] line at all), NO-BANNER, BAD-DIGEST.
# The screen path (the logo and the message on the TV) is the one thing a UART capture cannot show: a good UART line with a blank or garbled TV is his eye's finding, recorded, not retried.
set -u
row="${1:?usage: read_rows_r0592.sh <row 1|2|3> <capture>}"; cap="${2:?usage}"
[ -f "${cap}" ] || { echo "FAIL NO-CAPTURE ${cap}"; exit 1; }
# Gate 4 (2026-12-16): a real picocom capture ends its lines with CR LF and carries NUL bytes; the anchored STOPPED pattern read the board's complete line as cut (NO-STOPPED on
# r0592-f-norom.log). The capture is normalised (CR and NUL removed) into a private copy before any pattern is applied; the injections now include CR LF cases.
N="$(mktemp "${TMPDIR:-/tmp}/r0592_cap.XXXXXX")"; trap 'python3 -I -B -c "import os,sys;os.unlink(sys.argv[1])" "${N}" 2>/dev/null' EXIT
tr -d '\r\000' < "${cap}" > "${N}"; cap="${N}"
ks=$(grep -a -c '^\[KSROM\] ' "${cap}" || true)
okl=$(grep -a -m1 '^\[KSROM\] ok ' "${cap}" || true)
ref=$(grep -a -m1 '^\[KSROM\] REFUSED ' "${cap}" || true)
stp=$(grep -a -c '^\[KSROM\] STOPPED: no Kickstart ROM - the machine is not started\. Halting\.$' "${cap}" || true)
ban=$(grep -a -c 'Kickstart 1\.3 cold start' "${cap}" || true)
xd=$(grep -a -c '^\[XD\]' "${cap}" || true)
tok() { printf '%s\n' "$1" | sed -n 's/^\[KSROM\] REFUSED \(card\|absent\|size\|unknown\|read\)\b.*/\1/p'; }
fail() { echo "FAIL $1"; exit 1; }
[ "${ks}" -gt 0 ] || fail NO-KSROM
case "${row}" in
1|3)
    if [ -n "${ref}" ]; then
        t=$(tok "${ref}")
        [ "${row}" = 3 ] && [ "${t}" = absent ] && fail NOT-PUT-BACK
        fail "WRONG-CAUSE-${t:-unknown-token}"
    fi
    [ -n "${okl}" ] || fail NO-KSROM
    printf '%s\n' "${okl}" | grep -qE '^\[KSROM\] ok size=262144 sha256=[0-9a-f]{64}( |$)' || fail BAD-DIGEST
    [ "${ban}" -ge 1 ] || fail NO-BANNER
    grep -a 'Kickstart 1\.3 cold start' "${cap}" | grep -q '(checked at run time)' || fail NO-BANNER
    echo "PASS row ${row}: [KSROM] ok, the digest present, the Kickstart banner (checked at run time), no REFUSED" ;;
2)
    [ -z "${okl}" ] || fail FILE-STILL-THERE
    [ -n "${ref}" ] || fail NO-KSROM
    t=$(tok "${ref}")
    [ "${t}" = absent ] || fail "WRONG-CAUSE-${t:-unknown-token}"
    [ "${stp}" -eq 1 ] || fail NO-STOPPED
    [ "${ban}" -eq 0 ] || fail BANNER-AFTER-REFUSAL
    [ "${xd}" -eq 0 ] || fail XD-AFTER-REFUSAL
    echo "PASS row 2: [KSROM] REFUSED absent, the complete STOPPED line, no Kickstart banner, no [XD] line (the screen is his eye's)" ;;
*) echo "FAIL BAD-ROW ${row}"; exit 2 ;;
esac
