#!/bin/bash
# RESEARCH ONLY (Roadmap §6). Not wired into CMake.
#
# R0499-OQ1: did R0496's changed nasty-off grant cadence cost host time in the
# demo's heavy phase (the bplcon0=$2000 phase)? The demo's `ratio` there read 98
# on `r0484-bench` (2026-09-22) and 95 on `r0496-bench` (2026-09-24); R0487 §6's
# "2 % remaining margin" rests on the former.
#
# ANCHOR THE WINDOW ON THE PHASE, NEVER ON A FRAME NUMBER. The blind Gate 2's
# seventh attempt found that the two board captures are of the same PHASE at
# DIFFERENT frames: on r0484-bench the $2000 phase runs t=185-200s, frames
# 9262-10013 (both printed, capture3_demo.txt:14-17); on r0496-bench it runs
# t=180-195s and ends a whole 5 s sample earlier. Profiling "frames 9250-10250"
# on both sides would therefore compare DIFFERENT demo content and answer a
# question nobody asked.
#
# WHAT IS *NOT* CLAIMED. An earlier version of this file said the phase also
# BEGINS ~250 frames earlier after R0496 and called that corroborating
# evidence FOR the hypothesis, because "the demo's replayer advances on CPU
# work". THAT CLAIM IS WITHDRAWN - the blind Gate 2's eighth attempt refuted
# it on three counts, each verified at source:
#   (a) the r0484-bench START is not in the record. capture3_demo.txt is a
#       partial TRANSCRIPTION (its own header) with no sample between t=125s
#       and t=185s, though that header proves the samples existed
#       ("max_step_cck ... 243 (t=125s..180s)"). The start is bounded only to
#       (125s, 185s], which OVERLAPS r0496-bench's (175s, 180s]. Absence of
#       data is not data -- DTP-6.
#   (b) the causal premise is FALSE. This repository's own frozen trace of
#       this demo puts the replayer's row tick on VERTB, every 4 frames
#       (R0495 docs/gate0_research.md:50-51), with a CIA-B one-shot. It is
#       Amiga-time locked. More bus slots let a channel loop finish before its
#       timer fires; they do not advance the script.
#   (c) at 5 s sampling only the phase END is derivable, moving somewhere in
#       (0, 10) s -- one bin.
# Only the END shift is derivable, and it settles nothing either way.
#
# HYPOTHESIS (a hypothesis, not a finding): ADR-0036 A2 gives the 68000 a slot
# every ~5 colour clocks instead of every 8 against a busy nasty-off blit, so
# the guest executes MORE instructions in the same Amiga time in exactly this
# blit-heavy phase - host time the model must pay.
#
# THE COMPARISON. b4145f57 (R0496 Gate 3) against b4145f57^, which isolates
# R0496 from R0497 and R0498. Both built from their own worktree, so neither
# is the working tree.
#
# THE MEASURE, and why it is not the usual one. The standing measurement rule
# says compare at IDENTICAL GUEST WORKLOAD or normalise per CCK. Identical
# guest workload is UNATTAINABLE here and that is the point: the change alters
# how many bus slots the 68000 gets, so the guest genuinely diverges - the
# Workbench control below shows different `steps` and a different `pc` at the
# same frame. The comparison is therefore made at IDENTICAL AMIGA TIME, which
# this tool gives by construction: every window is 250 frames = 5 s of Amiga
# time whatever the guest did inside it. So:
#   host_ms  - THE MEASURE. Host wall time for 5 s of Amiga time. This is what
#              the board's `ratio` is made of, so a rise here is the candidate
#              explanation for the three lost points.
#   steps    - THE EXPLANATORY VARIABLE. Guest instructions in that same Amiga
#              time. The hypothesis predicts it RISES after R0496; if it does
#              not move in the heavy phase, the hypothesis is dead and OQ1
#              needs another one.
#
# CONTROL TAKEN 2026-09-24 (this host, Wb13_1.adf, 2000 frames) - and it says
# something the first reading of it missed. Across the eight windows, at guest
# workloads identical to within +-0.23 %, per-window host_ms differs run to run
# by -2.50 %, +0.06 %, +1.61 %, +0.08 %, +2.48 %, +1.31 %, -0.19 %, -0.35 %:
# a 4.97-POINT SPREAD. The board movement this item must explain is ~3 points.
#
# THEREFORE A SINGLE RUN PER BUILD CANNOT ANSWER THE QUESTION. The earlier
# reading called the frames 1750-2000 pair (+0.18 % steps, -0.35 % host_ms)
# "noise, as expected" - true, but ASSERTED rather than measured against the
# spread, and the spread is the finding. Any run must take N >= 5 passes per
# build, report the MEAN and the SPREAD per window, and treat any difference
# inside the spread as NO RESULT. Set OQ1_PASSES to choose N.
#
# The Workbench boot also cannot exercise the changed cadence in the first
# place - R0487 :244 (the Wb13_1.adf row: one grant per 47.6 CCK, 99.2 % STOP;
# NOT :242, which is the demo's heaviest-phase row at one per 6.11 and says the
# opposite of this point). So the control proves the INSTRUMENT and bounds its
# resolution; it says nothing about the hypothesis. The demo decides.
#
# Precisely named: that 4.97-point figure is the ONE-PASS-PER-BUILD difference,
# not a same-build run-to-run spread - no same-build repeat was ever taken.
# The operational conclusion (N >= 5, mean and spread, a difference inside the
# spread is no result) is unaffected.
#
# PREREQUISITE, the only one: the Capricorn One demo ADF on this host. It is
# not here - see NEXT_BENCH_SITTING.md. ROM and ADF are read in place.
#
# ONE MORE LIMIT OF THE INSTRUMENT, STATED BECAUSE IT IS NOT OBVIOUS.
# run_guest_perf.c emits a FIXED 250-frame window grid aligned from frame 0,
# and samples bplcon0 ONCE per window, at the boundary (see its printf). So
# selecting rows whose bplcon0 reads $2000 FILTERS frame-anchored windows; it
# does not ANCHOR them on the phase. With the phase starting at different
# frames in the two builds, the selected windows sit at different phase-relative
# offsets (up to 249 frames) and the first and last straddle the boundary by
# different amounts. This script therefore reports, for every selected window,
# its offset from the FIRST window in which $2000 was seen, and MARKS the
# straddling first and last as not comparable. It marks them; it does not drop
# them, and it prints two independent tables rather than a between-build
# comparison - the reader does that step. (An earlier header claimed it
# "compares only INTERIOR windows"; it never did.)
set -e
REPO=/home/francesco/projects/Aminds
ROM=${AMINDS_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}
ADF="${1:?usage: oq1_grant_cadence.sh <path to the demo ADF> [frames]}"
FRAMES="${2:-10500}"
PASSES="${OQ1_PASSES:-5}"
OUT="${OQ1_OUT:-$(mktemp -d)}"

for C in 'b4145f57^' b4145f57; do
  TAG=$(git -C "$REPO" rev-parse --short "$C")
  WT="$OUT/wt-$TAG"
  [ -d "$WT" ] || git -C "$REPO" worktree add --detach "$WT" "$C" >/dev/null
  gcc -O3 -g -I "$WT/include" -o "$OUT/perf-$TAG" \
      "$WT/tools/research/run_guest_perf.c" "$WT"/src/machine/*.c -lm
  echo "=== $C ($TAG) - $PASSES passes ==="
  for n in $(seq 1 "$PASSES"); do
    "$OUT/perf-$TAG" "$ROM" "$ADF" "$FRAMES" > "$OUT/perf-$TAG.pass$n.txt"
    echo "  pass $n done"
  done
done

echo
echo "=== the windows that decide - the \$2000 PHASE, wherever it falls ==="
echo "(phase-RELATIVE: window 0 is the first in which \$2000 was sampled;"
echo " windows 0 and LAST straddle the phase boundary and are NOT comparable)"
for TAG in $(git -C "$REPO" rev-parse --short 'b4145f57^') $(git -C "$REPO" rev-parse --short b4145f57); do
  echo "--- $TAG : mean and spread over $PASSES passes, by phase-relative index ---"
  # PARSE BY KEY, NEVER BY FIELD INDEX. run_guest_perf.c pads every field with
  # printf widths, so under the default FS a line splits as $4="host_ms=",
  # $5=<the number>, $6="steps=12345678" - and the indices shift with the
  # magnitude of the numbers. An earlier version of this script indexed
  # positionally: it printed the window's END FRAME in the mean_ms column and
  # the literal string "host_ms=" in the steps column, silently, no error.
  # LC_ALL=C because an it_IT locale prints a decimal comma and breaks awk's
  # arithmetic just as silently.
  for n in $(seq 1 "$PASSES"); do
    LC_ALL=C awk -v pass="$n" '/bplcon0=\$2000/ {
        w=$0; sub(/^frames[ ]*/,"",w); sub(/[ ]+host_ms.*/,"",w); gsub(/[ ]+/,"",w)
        m=$0; sub(/.*host_ms=[ ]*/,"",m); sub(/[ ].*/,"",m)
        t=$0; sub(/.*steps=[ ]*/,"",t);  sub(/[ ].*/,"",t)
        print pass, ++k, w, m+0, t+0 }' "$OUT/perf-$TAG.pass$n.txt"
  done | LC_ALL=C awk '
    { i=$2+0; ms=$4+0; st=$5+0
      n[i]++; sum[i]+=ms; sst[i]+=st; frames[i]=$3
      if(!(i in lo)||ms<lo[i])lo[i]=ms
      if(!(i in hi)||ms>hi[i])hi[i]=ms
      if(i>last)last=i }
    END { if(last==0){ print "  (no window sampled bplcon0=$2000)"; exit }
          print "  idx  window            mean_ms   min_ms   max_ms  spread%    mean_steps  n"
          for(i=1;i<=last;i++){ if(!(i in n)) continue; m=sum[i]/n[i]
            printf "  %3d  %-16s %8.1f %8.1f %8.1f  %6.2f  %12.0f %2d%s\n",
              i-1, frames[i], m, lo[i], hi[i],
              (m>0 ? 100*(hi[i]-lo[i])/m : 0), sst[i]/n[i], n[i],
              (i==1||i==last) ? "   <-- straddles the phase boundary, NOT comparable" : "" } }'
done
echo
echo "READ IT THIS WAY. Identical AMIGA time is guaranteed by construction (every"
echo "window is 250 frames). host_ms is the measure; steps is the explanatory"
echo "variable. A between-build difference INSIDE the per-window spread is NO"
echo "RESULT: the control of 2026-09-24 measured a 4.97-point one-pass-per-build difference"
echo "against a ~3-point board movement. Do NOT read a phase-start shift as"
echo "corroboration: the r0484-bench start is not in the record, and the"
echo "demo's replayer is VERTB-driven, not CPU-work-driven." 
echo
echo "artifacts in $OUT (worktrees included; git worktree prune after removing)"
