#!/usr/bin/env bash
#
# inject_sitting_r0592.sh - R0592 Gate 3 (the standing sitting-failure-modes rule; spec section 14): every foreseen failure of rows 1-3 written as a SYNTHETIC capture (text only; the digest is
# a made-up 64-hex, no ROM is read) and shown DISTINGUISHABLE by read_rows_r0592.sh: each verdict names its own cause. Exits 0 iff every case reads as declared.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R="${HERE}/read_rows_r0592.sh"
T="$(mktemp -d "${TMPDIR:-/tmp}/r0592_inj.XXXXXX")"; trap 'python3 -I -B -c "import shutil,sys;shutil.rmtree(sys.argv[1],ignore_errors=True)" "${T}"' EXIT
D=$(printf 'ab%.0s' $(seq 1 32))
OK="[KSROM] path=/aminds/ROM/Kickstart_A500.ROM
[KSROM] ok size=262144 sha256=${D} rom=\"Kickstart 1.3 rev 34.5 A500\" read_us=900 hash_us=7000"
BAN="=== Aminds R0449 - Kickstart 1.3 cold start === ROM 262144 bytes, sha256 abababababababab... (checked at run time), reset PC=\$00F800D2"
STOP="[KSROM] STOPPED: no Kickstart ROM - the machine is not started. Halting."
BAD=0
c() {   # c <name> <row> <want: PASS|FAIL token> <capture text>
    printf '%s\n' "$4" > "${T}/cap"
    local out; out=$(bash "${R}" "$2" "${T}/cap" 2>&1)
    case "${out}" in "$3"*) echo "  [PASS] ${1}: ${out}";; *) echo "  [FAIL] ${1}: got '${out}', want '$3'"; BAD=$((BAD+1));; esac
}
crl() { # crl <name> <row> <want> <capture text>: the same, written as a real picocom capture is (CR LF line ends, a NUL byte); Gate 4 2026-12-16, after the reader read row 2's complete line as cut
    printf '%s\n' "$4" | python3 -I -B -c "import sys;d=sys.stdin.buffer.read().replace(b'\n',b'\r\n');sys.stdout.buffer.write(b'\x00'+d)" > "${T}/cap"
    local out; out=$(bash "${R}" "$2" "${T}/cap" 2>&1)
    case "${out}" in "$3"*) echo "  [PASS] ${1}: ${out}";; *) echo "  [FAIL] ${1}: got '${out}', want '$3'"; BAD=$((BAD+1));; esac
}
echo "=== R0592 sitting-failure injection: rows 1-3, one synthetic capture per foreseen failure ==="
c "row1 good" 1 "PASS" "${OK}
${BAN}"
c "row1 unknown ROM (his file is not 1.3 rev 34.5)" 1 "FAIL WRONG-CAUSE-unknown" "[KSROM] path=x
[KSROM] REFUSED unknown size=262144 sha256=${D}
${STOP}"
c "row1 size" 1 "FAIL WRONG-CAUSE-size" "[KSROM] path=x
[KSROM] REFUSED size=524288 want=262144
${STOP}"
c "row1 card" 1 "FAIL WRONG-CAUSE-card" "[KSROM] REFUSED card init detail=cmd-timeout
${STOP}"
c "row1 read" 1 "FAIL WRONG-CAUSE-read" "[KSROM] path=x
[KSROM] REFUSED read code=read lba=2048
${STOP}"
c "row1 absent" 1 "FAIL WRONG-CAUSE-absent" "[KSROM] path=x
[KSROM] REFUSED absent fr=4
${STOP}"
c "row1 ok but no banner" 1 "FAIL NO-BANNER" "${OK}"
c "row1 banner says configure time" 1 "FAIL NO-BANNER" "${OK}
=== Aminds R0449 - Kickstart 1.3 cold start === ROM 262144 bytes, sha256 abababababababab... (checked at configure time), reset PC=\$00F800D2"
c "row1 digest cut short" 1 "FAIL BAD-DIGEST" "[KSROM] ok size=262144 sha256=abab rom=\"x\" read_us=1 hash_us=2
${BAN}"
c "no [KSROM] line at all (a pre-R0592 image)" 1 "FAIL NO-KSROM" "${BAN}"
c "row2 good" 2 "PASS" "[KSROM] path=/aminds/ROM/Kickstart_A500.ROM
[KSROM] REFUSED absent fr=4
${STOP}"
c "row2 the file was still there" 2 "FAIL FILE-STILL-THERE" "${OK}
${BAN}"
c "row2 unknown" 2 "FAIL WRONG-CAUSE-unknown" "[KSROM] REFUSED unknown size=262144 sha256=${D}
${STOP}"
c "row2 size" 2 "FAIL WRONG-CAUSE-size" "[KSROM] REFUSED size=1 want=262144
${STOP}"
c "row2 card" 2 "FAIL WRONG-CAUSE-card" "[KSROM] REFUSED card mount detail=mount
${STOP}"
c "row2 read" 2 "FAIL WRONG-CAUSE-read" "[KSROM] REFUSED read code=read lba=1
${STOP}"
c "row2 STOPPED line cut" 2 "FAIL NO-STOPPED" "[KSROM] REFUSED absent fr=4
[KSROM] STOPPED: no Kickstart ROM - the machine is not star"
c "row2 banner after the refusal" 2 "FAIL BANNER-AFTER-REFUSAL" "[KSROM] REFUSED absent fr=4
${STOP}
${BAN}"
c "row2 XD line after the refusal" 2 "FAIL XD-AFTER-REFUSAL" "[KSROM] REFUSED absent fr=4
${STOP}
[XD] drives.txt: absent - profile a500_pal"
c "row3 good" 3 "PASS" "${OK}
${BAN}"
c "row3 the file not put back" 3 "FAIL NOT-PUT-BACK" "[KSROM] REFUSED absent fr=4
${STOP}"
c "row3 unknown" 3 "FAIL WRONG-CAUSE-unknown" "[KSROM] REFUSED unknown size=262144 sha256=${D}
${STOP}"
crl "row1 good, CR LF" 1 "PASS" "${OK}
${BAN}"
crl "row2 good, CR LF" 2 "PASS" "[KSROM] path=/aminds/ROM/Kickstart_A500.ROM
[KSROM] REFUSED absent fr=5
${STOP}"
crl "row2 STOPPED line cut, CR LF" 2 "FAIL NO-STOPPED" "[KSROM] REFUSED absent fr=5
[KSROM] STOPPED: no Kickstart ROM - the machine is not star"
crl "row3 good, CR LF" 3 "PASS" "${OK}
${BAN}"
crl "row3 the file not put back, CR LF" 3 "FAIL NOT-PUT-BACK" "[KSROM] REFUSED absent fr=5
${STOP}"
[ "${BAD}" -eq 0 ] && { echo "inject_sitting_r0592: every case as declared; the screen path (TV) is his eye's, recorded as R-KS-LOOK"; exit 0; }
echo "inject_sitting_r0592: ${BAD} case(s) not as declared"; exit 1
