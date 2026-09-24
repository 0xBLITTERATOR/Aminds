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
# question nobody asked. It also cuts the other way and is worth stating: the
# phase arriving ~250 frames earlier after R0496 is itself corroborating
# evidence FOR the hypothesis, because the demo's replayer advances on CPU work
# and a guest given more bus slots gets through its script sooner in Amiga time.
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
# CONTROL ALREADY TAKEN (2026-09-24, this host, Wb13_1.adf, frames 1750-2000):
#   before  steps=13,775,633  host_ms=630.6
#   after   steps=13,800,663  host_ms=628.4
# +0.18 % steps, -0.35 % host_ms - noise, as expected: the Workbench boot is
# not blit-heavy (R0487 `:242` puts it at one grant per 47.6 CCK, 99.2 % STOP),
# so it cannot exercise the changed cadence. It proves the instrument, not the
# hypothesis. The demo is the workload that decides.
#
# PREREQUISITE, the only one: the Capricorn One demo ADF on this host. It is
# not here - see NEXT_BENCH_SITTING.md. ROM and ADF are read in place.
set -e
REPO=/home/francesco/projects/Aminds
ROM=${AMINDS_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}
ADF="${1:?usage: oq1_grant_cadence.sh <path to the demo ADF> [frames]}"
FRAMES="${2:-10500}"
OUT="${OQ1_OUT:-$(mktemp -d)}"

for C in 'b4145f57^' b4145f57; do
  TAG=$(git -C "$REPO" rev-parse --short "$C")
  WT="$OUT/wt-$TAG"
  [ -d "$WT" ] || git -C "$REPO" worktree add --detach "$WT" "$C" >/dev/null
  gcc -O3 -g -I "$WT/include" -o "$OUT/perf-$TAG" \
      "$WT/tools/research/run_guest_perf.c" "$WT"/src/machine/*.c -lm
  echo "=== $C ($TAG) ==="
  "$OUT/perf-$TAG" "$ROM" "$ADF" "$FRAMES" | tee "$OUT/perf-$TAG.txt"
done

echo
echo "=== the windows that decide - the \$2000 PHASE, wherever it falls ==="
echo "(phase-anchored: the frame numbers differ between the two builds, by design)"
for TAG in $(git -C "$REPO" rev-parse --short 'b4145f57^') $(git -C "$REPO" rev-parse --short b4145f57); do
  echo "--- $TAG ---"
  awk '/bplcon0=\$2000/' "$OUT/perf-$TAG.txt"
done
echo
echo "Compare host_ms per window (identical Amiga time by construction: every"
echo "window is 250 frames). steps is the explanatory variable. ALSO record WHERE"
echo "the phase starts in each run - if it starts earlier after R0496, that is"
echo "corroboration, not noise." 
echo
echo "artifacts in $OUT (worktrees included; git worktree prune after removing)"
