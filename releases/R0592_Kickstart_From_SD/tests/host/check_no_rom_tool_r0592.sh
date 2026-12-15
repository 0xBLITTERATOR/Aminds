#!/usr/bin/env bash
# R0592 AT-12 (spec KS-11.3): tools/check_no_rom_in_image.sh --selftest - S1-S8 on synthetic data and its seven mutants, each KILLED. The real-image controls
# (KS-11.4: the new shipped image exit 0, kernel8-r0591-shipped.img exit 1) are a freeze step run by hand (docs/gate3/no_rom_tool_controls.txt).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "${TMPDIR}"
OUT="$(mktemp "${TMPDIR}/r0592_norom.XXXXXX")"; trap 'rm -f "${OUT}"' EXIT
FAIL=0
bash "${REPO}/tools/check_no_rom_in_image.sh" --selftest > "${OUT}" 2>&1; rc=$?
cat "${OUT}"
npass=$(grep -c '^  \[PASS\]' "${OUT}"); nfail=$(grep -c '\[FAIL\]' "${OUT}")
if [ "${rc}" -eq 0 ] && [ "${nfail}" -eq 0 ] && [ "${npass}" -ge 27 ]; then echo "[PASS] check_no_rom_in_image.sh --selftest: ${npass} controls and mutants pass (rc 0)"
else echo "[FAIL] check_no_rom_in_image.sh --selftest: rc ${rc}, ${npass} pass, ${nfail} fail"; FAIL=1; fi
grep -q 'mutant M[1-7] ' "${OUT}" && [ "$(grep -c 'KILLED' "${OUT}")" -eq 7 ] && echo "[PASS] all seven mutants KILLED" || { echo "[FAIL] not all seven mutants KILLED"; FAIL=1; }
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-12 (no-ROM tool selftest): ALL CHECKS PASS" || echo "R0592 AT-12: FAIL"
exit "${FAIL}"
