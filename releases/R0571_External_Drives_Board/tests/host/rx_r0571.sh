#!/usr/bin/env bash
#
# rx_r0571.sh - R0571 T-RX (specs/external_drives_board.txt 13.9, 8.1; ADR-0092 D8.5): refexport_xd's power-on diskettes for DF1-DF3, the
# ROM and the ADFs read in place, only hashes and counts printed.
#   X1 `--adf-df1 X` with a500_pal_df1 and a field-0 script `0 disk insert df1 X` give the same F lines (the picture and the sound) and the
#      same END total over N fields;
#   X2 the barrier at which DF1's diskette is first in the hash: with --adf-df1 the FIRST barrier already differs from the same profile with
#      DF1 empty, and from the field-0 script's - the script cannot insert before the first step (its earliest event is applied at the first
#      step boundary, `E 0 0 ...`), --adf-df1 does, as the board's power-on loop does (FINDING F-RX: spec 13.9's
#      "equals a script that inserts DF1 before the first step" has no script form; the equality with the board's order is T-HASH's PASS);
#   X3 the manifest names the DF1 diskette: `adf df1 sha256 <hex> medium_id=<16 hex>`, the medium id equal to `oracle fnv` of the ADF;
#   X4 `--adf-df1` with the profile a500_pal: exit 2, `adf df1: not in the machine profile`;
#   X5 with --machine-profile a500_pal and no --adf-dfK, refexport_xd's manifest equals refexport_new's byte for byte (R0570 spec 10.3, the
#      DF0 profile's equality the goldens rest on), over N fields of the same title.
# Usage: bash rx_r0571.sh <build-dir> <work-dir> [N]        exit 0 iff X1-X5 hold
set -u
export LC_ALL=C
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "${W}"; W="$(cd "${W}" && pwd)"; N="${3:-300}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
WB="${F}/Wb13_1.adf"; EONB="${F}/Eon (The Black Lotus) B.adf"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
for x in refexport_xd refexport_new oracle; do [ -x "${B}/${x}" ] || { echo "  [FAIL] ${B}/${x} is missing"; exit 1; }; done
for f in "${ROM}" "${WB}" "${EONB}"; do [ -f "${f}" ] || { echo "  [FAIL] missing input: ${f}"; exit 1; }; done
ln -sfn "${EONB}" "${W}/df1.adf"
printf '0 disk insert df1 %s\n' "${W}/df1.adf" > "${W}/df1.script"
X="${B}/refexport_xd"
echo "=== R0571 T-RX: refexport_xd --adf-df1 (spec 13.9), ${N} fields ==="
nice -n 19 "${X}" --machine-profile a500_pal_df1 --rom "${ROM}" --adf "${WB}" --adf-df1 "${W}/df1.adf" --fields "${N}" --barriers "${W}/a.ambar" --out "${W}/a.man" 2> "${W}/a.err"; ea=$?
nice -n 19 "${X}" --machine-profile a500_pal_df1 --rom "${ROM}" --adf "${WB}" --script "${W}/df1.script" --fields "${N}" --barriers "${W}/b.ambar" --out "${W}/b.man" 2> "${W}/b.err"; eb=$?
nice -n 19 "${X}" --machine-profile a500_pal_df1 --rom "${ROM}" --adf "${WB}" --fields "${N}" --barriers "${W}/c.ambar" --out "${W}/c.man" 2> "${W}/c.err"; ec=$?
[ "${ea}" -eq 0 ] && [ "${eb}" -eq 0 ] && [ "${ec}" -eq 0 ] || bad "an exporter run failed (exits ${ea} ${eb} ${ec})"
if cmp -s <(grep -E '^(F|END) ' "${W}/a.man") <(grep -E '^(F|END) ' "${W}/b.man"); then ok "X1 --adf-df1 and the field-0 script give the same $(grep -c '^F ' "${W}/a.man") F lines and END ($(grep '^END' "${W}/a.man"))"
else bad "X1 the F lines or END differ between --adf-df1 and the field-0 script"; fi
r0() { od -An -tx1 -j "$2" -N 24 "$1" | tr -d ' \n'; }   # the first barrier record (after the 8-byte magic and the 24-byte header)
A0=$(r0 "${W}/a.ambar" 32); B0=$(r0 "${W}/b.ambar" 32); C0=$(r0 "${W}/c.ambar" 32)
# [Gate 3 fix, recorded: X2 first asserted that the field-0 script's first barrier equals the empty run's; the run (2a9b0335) showed all three
#  first barriers distinct - the script's event is applied at the first step boundary (E 0 0 20), after one step and BEFORE the first barrier
#  of line 0 - so the assertion is restated: --adf-df1's first barrier already holds DF1's medium (differs from DF1 empty) and differs from the
#  script form's, the insert made before the first step as the board's power-on loop makes it.]
[ -n "${A0}" ] && [ "${A0}" != "${C0}" ] && [ "${A0}" != "${B0}" ] \
    && ok "X2 the first barrier: --adf-df1's (${A0:32:16}) differs from DF1 empty (${C0:32:16}) and from the field-0 script's (${B0:32:16}), whose event is applied after the first step ($(grep -m1 '^E ' "${W}/b.man" | awk '{print $1, $2, $3, $4, $5}'); F-RX)" \
    || bad "X2 first barriers: --adf-df1 ${A0:32:16}, script ${B0:32:16}, empty ${C0:32:16}"
LINE=$(grep -m1 '^adf df1 sha256 ' "${W}/a.man"); MID=$(printf '%s\n' "${LINE}" | sed -n 's/.* medium_id=\([0-9a-f]\{16\}\)$/\1/p')
[ -n "${MID}" ] && [ "${MID}" = "$("${B}/oracle" fnv "${EONB}")" ] && [ "$(printf '%s\n' "${LINE}" | awk '{print $4}')" = "$(sha256sum "${EONB}" | cut -d' ' -f1)" ] \
    && ok "X3 the manifest's 'adf df1 sha256 ... medium_id=${MID}', equal to oracle fnv and sha256 of the ADF" || bad "X3 the manifest's DF1 line '${LINE}'"
nice -n 19 "${X}" --machine-profile a500_pal --rom "${ROM}" --adf "${WB}" --adf-df1 "${W}/df1.adf" --fields 2 --out "${W}/d.man" > /dev/null 2> "${W}/d.err"; ed=$?
[ "${ed}" -eq 2 ] && grep -qF 'adf df1: not in the machine profile' "${W}/d.err" && ok "X4 --adf-df1 with a500_pal: exit 2, 'adf df1: not in the machine profile'" || bad "X4 exit ${ed}: $(head -1 "${W}/d.err")"
nice -n 19 "${X}" --machine-profile a500_pal --rom "${ROM}" --adf "${WB}" --fields "${N}" --title t --commit c --out "${W}/e.man" 2> /dev/null
nice -n 19 "${B}/refexport_new" --rom "${ROM}" --adf "${WB}" --fields "${N}" --title t --commit c --out "${W}/f.man" 2> /dev/null
cmp -s "${W}/e.man" "${W}/f.man" && ok "X5 refexport_xd (a500_pal) and refexport_new: manifests byte-identical over ${N} fields ($(sha256sum "${W}/e.man" | cut -c1-16)...)" || bad "X5 the DF0-profile manifests differ"
for f in a.ambar b.ambar c.ambar a.man b.man c.man d.man e.man f.man a.err b.err c.err d.err df1.script df1.adf; do [ -e "${W}/${f}" ] && rm "${W}/${f}"; done
echo "T-RX: $([ "${rc}" -eq 0 ] && echo PASS || echo FAIL)"
exit "${rc}"
