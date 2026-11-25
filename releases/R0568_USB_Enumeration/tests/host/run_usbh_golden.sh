#!/usr/bin/env bash
# run_usbh_golden.sh - R0568 Gate 3 (spec revision 5, 11.2): runs a golden-transcript test (T-ENUM, T-BOOT) after checking that its golden
# directory still holds exactly the files its SHA256SUMS pins (each golden reviewed by hand at Gate 3 and pinned; a regenerated golden that
# was not re-pinned FAILS here). Model in force: Opus 5.5.
# Usage: bash run_usbh_golden.sh <test executable> <golden dir>
set -u
EXE="${1:?usage: run_usbh_golden.sh <exe> <golden dir>}"; DIR="${2:?usage}"
( cd "${DIR}" && sha256sum --quiet -c SHA256SUMS ) || { echo "[FAIL] ${DIR}: the goldens differ from their pins (SHA256SUMS)"; exit 1; }
n_pin="$(wc -l < "${DIR}/SHA256SUMS")"; n_txt="$(ls "${DIR}"/*.txt | wc -l)"
[ "${n_pin}" = "${n_txt}" ] || { echo "[FAIL] ${DIR}: ${n_txt} goldens, ${n_pin} pinned"; exit 1; }
echo "  [PASS] ${DIR##*/}: ${n_pin} goldens equal their pinned sha256"
exec "${EXE}" "${DIR}"
