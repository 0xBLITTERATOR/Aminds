#!/usr/bin/env bash
# P1c (revision 3): the real-threads test of the header, 20,000 fields per configuration; ThreadSanitizer once; the weak mutants (they are caught only rarely by real threads).
# usage: run_threads.sh [outdir]   (the output directory is CREATED: Gate 2 attempt 2, N6, found that revision 2's script failed without it)
set -u
cd "$(dirname "$0")"; O=${1:-out2}; mkdir -p "$O" || exit 1
for cfg in "5 2 1 2" "5 2 1 1" "5 2 0 1" "6 2 1 2" "4 2 1 2" "5 1 1 1" "5 1 1 2" "5 0 1 1" "4 0 1 1"; do set -- $cfg
  gcc -O2 -pthread -DNBUF=$1 -DHOLDP=$2 -DLATCHED=$3 -DSTAGES=$4 -o "$O/xt" p1_threads.c || exit 1; "$O/xt"; done > "$O/p1_threads.out"
gcc -O1 -g -pthread -fsanitize=thread -DNBUF=5 -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -o "$O/xt" p1_threads.c || exit 1
"$O/xt" > "$O/p1_threads_tsan_run.out" 2> "$O/tsan.err"; echo "tsan warnings: $(grep -c 'WARNING: ThreadSanitizer' "$O/tsan.err")" > "$O/p1_threads_tsan.out"
{ for m in MUT_SPLIT_WORD MUT_NO_UNCONSUMED MUT_REL_ALL; do echo "# $m (3 runs)"; for i in 1 2 3; do
   gcc -O2 -pthread -DNBUF=5 -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -D$m -o "$O/xt" p1_threads.c 2>/dev/null || { echo "(not applicable to the threads test)"; break; }; "$O/xt"; done; done; } > "$O/p1_threads_mutants.out"
rm -f "$O/xt" "$O/tsan.err" "$O/p1_threads_tsan_run.out"
cat "$O/p1_threads.out" "$O/p1_threads_tsan.out" "$O/p1_threads_mutants.out"
