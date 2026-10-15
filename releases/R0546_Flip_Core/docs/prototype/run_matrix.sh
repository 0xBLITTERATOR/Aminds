#!/usr/bin/env bash
# P1 (revision 3): the stateful explorer over the configurations and mutants of ADR-0084 rev 3 D4.8; random runs at a larger bound.  usage: run_matrix.sh <outdir> [jobs]
# Each line: tag N HOLDP LATCHED STAGES LAM F V extra-flags.  HOLDP = periods of hold after the reply (0 released at the reply); STAGES = the latched pipeline (2 = Gate 2 attempt 2 B2).
# Output: <outdir>/<tag>.out (one header line, one result line).
set -u
cd "$(dirname "$0")"; O=${1:-out}; JOBS=${2:-4}; mkdir -p "$O"; rm -f "$O"/*.out "$O"/x_*
cat > "$O/jobs.txt" <<'EOL'
e_n4_p2_o1 4 2 0 1 1 5 4
e_n4_p2_o2s1 4 2 1 1 1 5 4
e_n4_p2_o2s2 4 2 1 2 1 5 4
e_n5_p2_o1 5 2 0 1 1 6 5
e_n5_p2_o2s1 5 2 1 1 1 6 5
e_n5_p2_o2s2 5 2 1 2 1 6 5
e_n5_p2_o2s2_lam0 5 2 1 2 0 6 5
e_n6_p2_o1 6 2 0 1 1 6 5
e_n6_p2_o2s1 6 2 1 1 1 6 5
e_n6_p2_o2s2 6 2 1 2 1 6 5
e_n5_p1_o2s1 5 1 1 1 1 6 5
u_n4_p1_o2s2 4 1 1 2 1 5 4
u_n5_p1_o2s2 5 1 1 2 1 6 5
u_n6_p1_o2s2 6 1 1 2 1 6 5
u_n4_p0_o2s1 4 0 1 1 1 5 4
u_n5_p0_o2s1 5 0 1 1 1 6 5
m4_MUT_SPLIT_WORD 4 2 1 2 1 5 4 -DMUT_SPLIT_WORD
m4_MUT_NO_UNCONSUMED 4 2 1 2 1 5 4 -DMUT_NO_UNCONSUMED
m4_MUT_REL_ALL 4 2 1 2 1 5 4 -DMUT_REL_ALL
m4_MUT_REL_EARLY 4 2 1 2 1 5 4 -DMUT_REL_EARLY
m4_MUT_HOLD_ISSUE 4 2 1 2 1 5 4 -DMUT_HOLD_ISSUE
m4_MUT_BUSY_LATE 4 2 1 2 1 5 4 -DMUT_BUSY_LATE
m4_MUT_NO_BUSY 4 2 1 2 1 5 4 -DMUT_NO_BUSY
m5_MUT_SPLIT_WORD 5 2 1 2 1 6 5 -DMUT_SPLIT_WORD
m5_MUT_NO_UNCONSUMED 5 2 1 2 1 6 5 -DMUT_NO_UNCONSUMED
m5_MUT_REL_ALL 5 2 1 2 1 6 5 -DMUT_REL_ALL
m5_MUT_REL_EARLY 5 2 1 2 1 6 5 -DMUT_REL_EARLY
m5_MUT_HOLD_ISSUE 5 2 1 2 1 6 5 -DMUT_HOLD_ISSUE
m5_MUT_BUSY_LATE 5 2 1 2 1 6 5 -DMUT_BUSY_LATE
m5_MUT_NO_BUSY 5 2 1 2 1 6 5 -DMUT_NO_BUSY
EOL
runone() { tag=$1; n=$2; hp=$3; la=$4; st=$5; lam=$6; f=$7; v=$8; shift 8
  gcc -O2 -DNBUF=$n -DHOLDP=$hp -DLATCHED=$la -DSTAGES=$st -DLAM=$lam -DFIELDS=$f -DTARGETS=$v -DVBITS=27 "$@" -o "$O/x_$tag" p1_explore.c || exit 1
  { "$O/x_$tag"; } > "$O/$tag.out" 2>&1; rm -f "$O/x_$tag"; }
export -f runone; export O
xargs -P "$JOBS" -L1 bash -c 'runone "$@"' _ < "$O/jobs.txt"
# random runs at a larger bound (Q = 3 ticks per period, 8 fields, 8 targets), 5,000,000 runs each, seed 7
cat > "$O/rjobs.txt" <<'EOL'
r_n4_p2_o1 4 2 0 1 2 8 8
r_n5_p2_o1 5 2 0 1 2 8 8
r_n6_p2_o1 6 2 0 1 2 8 8
r_n4_p2_o2s2 4 2 1 2 2 8 8
r_n5_p2_o2s2 5 2 1 2 2 8 8
r_n6_p2_o2s2 6 2 1 2 2 8 8
r_n5_p2_o2s1 5 2 1 1 2 8 8
ru_n5_p1_o2s2 5 1 1 2 2 8 8
ru_n5_p0_o2s1 5 0 1 1 2 8 8
rm5_MUT_SPLIT_WORD 5 2 1 2 2 8 8 -DMUT_SPLIT_WORD
rm5_MUT_NO_UNCONSUMED 5 2 1 2 2 8 8 -DMUT_NO_UNCONSUMED
rm5_MUT_REL_ALL 5 2 1 2 2 8 8 -DMUT_REL_ALL
rm5_MUT_REL_EARLY 5 2 1 2 2 8 8 -DMUT_REL_EARLY
rm5_MUT_HOLD_ISSUE 5 2 1 2 2 8 8 -DMUT_HOLD_ISSUE
rm5_MUT_BUSY_LATE 5 2 1 2 2 8 8 -DMUT_BUSY_LATE
rm5_MUT_NO_BUSY 5 2 1 2 2 8 8 -DMUT_NO_BUSY
EOL
runrand() { tag=$1; n=$2; hp=$3; la=$4; st=$5; lam=$6; f=$7; v=$8; shift 8
  gcc -O2 -DNBUF=$n -DHOLDP=$hp -DLATCHED=$la -DSTAGES=$st -DQ=3 -DLAM=$lam -DFIELDS=$f -DTARGETS=$v "$@" -o "$O/x_$tag" p1_explore.c || exit 1
  { "$O/x_$tag" 5000000 7; } > "$O/$tag.out" 2>&1; rm -f "$O/x_$tag"; }
export -f runrand
xargs -P "$JOBS" -L1 bash -c 'runrand "$@"' _ < "$O/rjobs.txt"
rm -f "$O/jobs.txt" "$O/rjobs.txt"
for f in "$O"/*.out; do echo "--- $(basename $f)"; cat "$f"; done
