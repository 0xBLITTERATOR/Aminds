#!/usr/bin/env bash
#
# mutate_flip_cells.sh - R0546 Gate 3 part A (ADR-0084 D4.8, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
# A-Q6 b"; specs/flip_core.md 3.5 T-MUT): THE MUTANTS OF THE PROTOCOL, each APPLIED TO A COPY OF THE HEADER - the copy is
# src/hal/rpi4/smp_flip_cells.h with `#define MUT_<name> 1` inserted after its include guard, placed in a scratch include directory ahead of
# the real one - and run through the explorer (flip_cells_explore.c) on the hold-2P / two-stage model:
#   exhaustive at N = 4 (5 fields x 4 targets) and N = 5 (6 x 5)   = T-SENSE's mutant half
#   random at N = 5, 5,000,000 schedules, 8 x 8, Q = 3, seed 7    = T-RANDOM's mutant half
# Killed (violating runs > 0 in all three): MUT_SPLIT_WORD (back as two words, tail stored before busy), MUT_NO_UNCONSUMED (the cut ignores
# slots in [tail, head)), MUT_REL_ALL (every hold released whenever core 2 looks), MUT_REL_EARLY (a hold released one tick early),
# MUT_HOLD_ISSUE (the hold anchored at the issue, not the reply), MUT_NO_BUSY (the taken buffer never marked busy).
# Equivalent, REPORTED AS SURVIVING (never hidden; ADR-0084 D4.8): MUT_BUSY_LATE (the request posted before the reservation is stored) - the
# unconsumed publication is still reserved by `tail`, so the order is not a safety condition; it is kept defensively, because on the hardware
# a store-release does not order the later mailbox MMIO write after it (device memory).
# MUT_ACQ_RELAXED (the head load relaxed) is not an explorer mutant (the explorer's fibers are coroutines on one thread: no memory model);
# run_flip_cells_tests.sh runs it under ThreadSanitizer and reports the result (SPEC 3.5).
# Every result line must also equal the prototype's line of the same tag (docs/prototype/p1_matrix_summary.out).
# Usage: bash mutate_flip_cells.sh [out-dir] [jobs]   (out-dir is created; default build-r0546-cells/mut). Exit 0 iff every killed mutant is
#        killed in all three runs and the equivalent one survives all three (a killed MUT_BUSY_LATE would contradict D4.8 and FAILS too).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
PROTO="${ROOT}/releases/R0546_Flip_Core/docs/prototype"
REAL="${ROOT}/src/hal/rpi4/smp_flip_cells.h"
O="${1:-${ROOT}/build-r0546-cells/mut}"; JOBS="${2:-3}"
mkdir -p "${O}" || { echo "[FAIL] cannot create ${O}"; exit 2; }
O="$(cd "${O}" && pwd)"; rm -rf "${O}"/*
KILLED="MUT_SPLIT_WORD MUT_NO_UNCONSUMED MUT_REL_ALL MUT_REL_EARLY MUT_HOLD_ISSUE MUT_NO_BUSY"
EQUIV="MUT_BUSY_LATE"
: > "${O}/jobs.txt"
for m in ${KILLED} ${EQUIV}; do
    mkdir -p "${O}/inc_${m}"
    awk -v m="${m}" '{print} /^#define AMINDS_HAL_RPI4_SMP_FLIP_CELLS_H$/ && !d {print "#define " m " 1   /* R0546 mutate_flip_cells.sh: this copy carries the mutant */"; d=1}' "${REAL}" > "${O}/inc_${m}/smp_flip_cells.h"
    grep -q "^#define ${m} 1" "${O}/inc_${m}/smp_flip_cells.h" || { echo "[FAIL] cannot plant ${m} in the copy"; exit 2; }
    echo "m4_${m} ${m} 4 5 4 e" >> "${O}/jobs.txt"; echo "m5_${m} ${m} 5 6 5 e" >> "${O}/jobs.txt"; echo "rm5_${m} ${m} 5 8 8 r" >> "${O}/jobs.txt"
done
one() { tag=$1; m=$2; n=$3; f=$4; v=$5; kind=$6
  if [ "$kind" = e ]; then
    gcc -O2 -I"${O}/inc_${m}" -DNBUF=$n -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -DLAM=1 -DFIELDS=$f -DTARGETS=$v -DVBITS=27 -o "${O}/x_$tag" "${HERE}/flip_cells_explore.c" || { echo "build failed" > "${O}/$tag.out"; exit 0; }
    "${O}/x_$tag" > "${O}/$tag.out" 2>&1
  else
    gcc -O2 -I"${O}/inc_${m}" -DNBUF=$n -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -DQ=3 -DLAM=2 -DFIELDS=$f -DTARGETS=$v -o "${O}/x_$tag" "${HERE}/flip_cells_explore.c" || { echo "build failed" > "${O}/$tag.out"; exit 0; }
    "${O}/x_$tag" 5000000 7 > "${O}/$tag.out" 2>&1
  fi
  rm -f "${O}/x_$tag"; }
export -f one; export O HERE
xargs -P "${JOBS}" -L1 bash -c 'one "$@"' _ < "${O}/jobs.txt"
FAIL=0
for m in ${KILLED} ${EQUIV}; do
    res=""; allk=1; nonek=1
    for tag in "m4_${m}" "m5_${m}" "rm5_${m}"; do
        got="$(tail -1 "${O}/${tag}.out")"; want="$(sed -n "s/^${tag}  *//p" "${PROTO}/p1_matrix_summary.out")"
        n=$(echo "${got}" | sed -n 's/.*violating\(_runs\)\{0,1\}=\([0-9]*\).*/\2/p')
        [ "${got}" = "${want}" ] || { echo "  [FAIL] T-MUT ${tag}: differs from the prototype's figure: got '${got}' want '${want}'"; FAIL=1; }
        [ "${n:-0}" -gt 0 ] && nonek=0 || allk=0
        res="${res} ${tag%%_*}=${n:-?}"
    done
    case " ${KILLED} " in
        *" ${m} "*) [ "${allk}" -eq 1 ] && echo "  [PASS] T-MUT ${m} killed:${res} (violating runs; = PROTO)" || { echo "  [FAIL] T-MUT ${m} not killed in every run:${res}"; FAIL=1; };;
        *)          [ "${nonek}" -eq 1 ] && echo "  [PASS] T-MUT ${m} SURVIVES, as declared (equivalent, ADR-0084 D4.8):${res}" || { echo "  [FAIL] T-MUT ${m} was killed, against D4.8's equivalence:${res}"; FAIL=1; };;
    esac
done
rm -rf "${O}"/inc_* "${O}/jobs.txt"
exit "${FAIL}"
