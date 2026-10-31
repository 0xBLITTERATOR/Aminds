#!/usr/bin/env bash
# mutate_flip_cal_reading.sh - R0546 Gate 3 part A (specs/flip_core.md 9.3, 13.9): THE MUTANTS OF THE READING OF SITTING (a). Each mutant edits a
# scratch copy of flip_cal_reading.py or of its Perl second reader flip_cal_reading_2.sh (the committed synthetic cases are copied beside them) and
# runs the self-test, which must then FAIL (a changed outcome, or the two readers disagreeing on a committed case). The unmutated copy must pass.
# Usage: bash mutate_flip_cal_reading.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_mcal.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
fresh() { rm -rf "${X}/t"; mkdir -p "${X}/t"; cp "${HERE}/flip_cal_reading.py" "${HERE}/flip_cal_reading_2.sh" "${X}/t/"; cp -r "${HERE}/cal_synthetic" "${X}/t/"; }
edit() { python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:60]); open(p,"w").write(t.replace(o,n,1))' "${X}/t/$1" "$2" "$3"; }
run() { python3 -I -B "${X}/t/flip_cal_reading.py" --selftest > "${X}/out" 2>&1; }
fresh; if run; then echo "  [PASS] identity: the unmutated readers pass their self-test"; BAD=0; else echo "  [FAIL] identity"; BAD=1; fi
K=0; N=0
mut() { N=$((N + 1)); if run; then echo "  [FAIL] survives: $1"; BAD=1; else K=$((K + 1)); echo "  [PASS] killed: $1 ($(grep -m1 '\[FAIL\]' "${X}/out" | sed 's/^ *\[FAIL\] selftest //' | cut -c1-90))"; fi; }
fresh; edit flip_cal_reading.py 'RHO, ROWS, P, STEPS = 16, 512, 20000, 20' 'RHO, ROWS, P, STEPS = 15, 512, 20000, 20'; mut "python: rho 16 -> 15"
fresh; edit flip_cal_reading.py '10 * f["ex"] >= 9 * f["nread"]' '10 * f["ex"] >= 8 * f["nread"]'; mut "python: O1's explained share 90 % -> 80 %"
fresh; edit flip_cal_reading.py '10 * f["nread"] >= 9 * f["V"]' 'f["nread"] >= 0'; mut "python: O1's coverage clause (read >= 0.9 V) dropped"
fresh; edit flip_cal_reading.py 'lmax = math.ceil((smax + J) / 1000.0)' 'lmax = math.floor((smax + J) / 1000.0)'; mut "python: L_max's ceiling -> floor"
fresh; edit flip_cal_reading.py '+ max((s["rt"][3] for s in steps), default=0)
    out.append' '+ 0
    out.append'; mut "python: J without the round trip's maximum"
fresh; edit flip_cal_reading.py 'phi = reduce_phi(phi1(first) - J)' 'phi = reduce_phi(phi1(first))'; mut "python: O2's phi without - J"
fresh; edit flip_cal_reading.py 'return 2.0 * se, 1000.0 * b' 'return se, 1000.0 * b'; mut "python: e_fit one standard error, not two"
fresh; edit flip_cal_reading.py 'E.append((phi1(k) + (spacing[k] if kind == "b" else 0), row2))' 'E.append((phi1(k) + (2000 if kind == "b" else 0), row2))'; mut "python: a B-begins edge at the nominal 2,000 us, not the printed median"
fresh; edit flip_cal_reading.py 'if len(readable) < 2: return ("unreadable", None)' 'if len(readable) < 1: return ("unreadable", None)'; mut "python: a step readable with one photograph"
fresh; edit flip_cal_reading.py 'or 2 * hrt_max > 12000' 'or 2 * hrt_max > 13000'; mut "python: S2's bound 12 ms -> 13 ms"
fresh; edit flip_cal_reading.py '"yes" if nreadable >= 16 else "NO")' '"yes" if nreadable >= 15 else "NO")'; mut "python: VA3 16 -> 15 (the printed verdict)"
fresh; edit flip_cal_reading.py 'if second: stops.append("S4")' 'pass'; mut "python: an unclassified second sitting is not S4 (C-B7)"
fresh; edit flip_cal_reading_2.sh 'my ($RHO, $ROWS, $P, $STEPS) = (16, 512, 20000, 20);' 'my ($RHO, $ROWS, $P, $STEPS) = (17, 512, 20000, 20);'; mut "perl: rho 16 -> 17"
fresh; edit flip_cal_reading_2.sh 'my $J = ($skmax - $skmin) + $rtmax;' 'my $J = ($skmax - $skmin);'; mut "perl: J without the round trip's maximum"
fresh; edit flip_cal_reading_2.sh 'my $lmax = ceil(($smax + $J) / 1000.0);' 'my $lmax = floor(($smax + $J) / 1000.0);'; mut "perl: L_max's ceiling -> floor"
echo "mutate_flip_cal_reading: ${K}/${N} killed"
[ "${BAD}" -eq 0 ] && [ "${K}" -eq "${N}" ]
