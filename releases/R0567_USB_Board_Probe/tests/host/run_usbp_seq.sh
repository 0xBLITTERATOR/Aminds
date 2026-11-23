#!/usr/bin/env bash
# run_usbp_seq.sh - R0567 Gate 3, T-SEQ (spec 11; AT-5). Model in force: Opus 5.5.
# The golden transcripts (golden/*.txt, one per scenario; generated once at Gate 3 by test_usbp_seq --write, the nominal one reviewed by hand
# against spec 7, docs/gate3_record.txt) are PINNED: golden/SHA256SUMS must have the sha256 below and every file must match it, so a golden
# cannot be regenerated without a reviewed edit of this line. Then the T-SEQ binary runs every scenario against them, under a 60 s bound
# (a probe loop without its bound, mutant K12, ends as a failure).
# Usage: bash run_usbp_seq.sh <test_usbp_seq binary>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SUMS_SHA=6e4cbb584458b0580f0aadce133e6d4e1e696feef0f2cd6d9ae90c8ed7d73359   # golden/SHA256SUMS, 47 transcripts, pinned at Gate 3
BIN="${1:?usage: run_usbp_seq.sh <test_usbp_seq binary>}"
got="$(sha256sum "${HERE}/golden/SHA256SUMS" | cut -d' ' -f1)"
[ "${got}" = "${SUMS_SHA}" ] || { echo "[FAIL] T-SEQ: golden/SHA256SUMS is ${got}, not the pinned ${SUMS_SHA}"; exit 1; }
( cd "${HERE}/golden" && sha256sum --quiet -c SHA256SUMS ) || { echo "[FAIL] T-SEQ: a golden transcript differs from its pinned sha256"; exit 1; }
[ "$(ls "${HERE}/golden"/*.txt | wc -l)" = "$(wc -l < "${HERE}/golden/SHA256SUMS")" ] || { echo "[FAIL] T-SEQ: a golden transcript is not pinned"; exit 1; }
echo "  [PASS] T-SEQ: the $(wc -l < "${HERE}/golden/SHA256SUMS") golden transcripts match their pinned sha256 (SHA256SUMS ${SUMS_SHA:0:12})"
timeout 60 "${BIN}" "${HERE}/golden"; rc=$?
[ "${rc}" = 124 ] && echo "[FAIL] T-SEQ: the run did not end within 60 s (an unbounded wait)"
exit "${rc}"
