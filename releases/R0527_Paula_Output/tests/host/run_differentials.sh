#!/usr/bin/env bash
# R0527 - the four differentials in one go, sharing one work directory so each variant is built once and each baseline run once:
# T-OPEN-EQ, T-IDLE, T-BLIND, T-TAIL (Gate 4 instruments, long). Logs: logs/r0527_t_<name>.log. Usage: run_differentials.sh [work-dir]
# (the work directory should NOT be on a nearly full tmpfs: the builds and the runs write about a gigabyte).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; REPO="$(cd "${HERE}/../../../.." && pwd)"
export R0527_WORK="${1:-${R0527_WORK:-${TMPDIR:-/tmp}/r0527_diff}}"; mkdir -p "${R0527_WORK}" "${REPO}/logs"
rc=0
for n in open_eq idle blind tail; do
    bash "${HERE}/t_${n}.sh" > "${REPO}/logs/r0527_t_${n}.log" 2>&1; r=$?
    echo "t_${n}: rc ${r} ($(grep -c '\[PASS\]' "${REPO}/logs/r0527_t_${n}.log") PASS, $(grep -c '\[FAIL\]' "${REPO}/logs/r0527_t_${n}.log") FAIL)"
    [ "${r}" -eq 0 ] || rc=1
done
exit "${rc}"
