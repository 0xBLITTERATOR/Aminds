#!/usr/bin/env bash
#
# frame_sweep.sh -- R0378. Run the group-0 frame instrument across a whole
# decoded corpus and aggregate, so the campaign's headline figures can be
# regenerated rather than trusted.
#
# Usage: tools/frame_sweep.sh <decoded-v1-dir> [build-dir]
set -u
DIR="${1:?usage: frame_sweep.sh <decoded-v1-dir> [build-dir]}"
BUILD="${2:-build}"
TMP=$(mktemp -d)
trap 'rm -rf "${TMP}"' EXIT

n=0
for f in "${DIR}"/*.json; do
    [ -f "$f" ] || continue
    python3 tools/vecflat.py "$f" > "${TMP}/flat" 2>/dev/null || continue
    "${BUILD}/am68k_frames" < "${TMP}/flat" > "${TMP}/ours" 2>/dev/null || continue
    python3 tools/vecquery_frame.py "$f" "${TMP}/ours" --terse >> "${TMP}/all" 2>/dev/null
    n=$((n+1))
    printf '\r  swept %3d families' "$n" >&2
done
printf '\n' >&2

python3 - "${TMP}/all" "$n" <<'PY'
import sys, collections
tally, field = collections.Counter(), collections.Counter()
for line in open(sys.argv[1]):
    p = line.rstrip('\n').split('\t')
    if len(p) != 3: continue
    (tally if p[0] == 'T' else field)[p[1]] += int(p[2])
print("  === group-0 frame sweep: %s families ===" % sys.argv[2])
for k in ('cases', 'refused (NOT_IMPLEMENTED)',
          'CONVENTION published WITHOUT a frame (STOP/MOVEM/RTR class)',
          'both raise an address error',
          'only the CORPUS raises one', 'only THIS MODEL raises one',
          'both fault, frame not fully observable (excluded)',
          'both fault, but the frame lands at a DIFFERENT SSP',
          'both fault, same SSP - frame comparable',
          'unparsed by the runner',
          '(of the faulting cases, A7 changed meaning: user -> supervisor)'):
    if tally[k]:
        print("    %-58s %8d" % (k, tally[k]))
c = tally['both fault, same SSP - frame comparable']
if c:
    print("    ---- word by word, over %d comparable frames ----" % c)
    for name in ('SSW defined bits (R/W, I/N, FC)', 'access address',
                 'status register', 'instruction register',
                 'program counter', 'SSW undefined bits (11)'):
        ok, bad = field[name+' AGREE'], field[name+' DIFFER']
        print("      %-34s agree %7d (%5.1f%%)   differ %7d"
              % (name, ok, 100.0*ok/c, bad))
    defined_ok = c
    for name in ('SSW defined bits (R/W, I/N, FC)', 'access address', 'status register'):
        defined_ok = min(defined_ok, field[name+' AGREE'])
    print("    (lower bound on frames agreeing on ALL THREE defined fields: >= %d)"
          % max(0, c - sum(field[n+' DIFFER'] for n in
                ('SSW defined bits (R/W, I/N, FC)', 'access address', 'status register'))))
PY
